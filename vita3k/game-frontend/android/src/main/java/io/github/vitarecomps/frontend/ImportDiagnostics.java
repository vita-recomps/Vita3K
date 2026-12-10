// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

package io.github.vitarecomps.frontend;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.graphics.Point;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.BatteryManager;
import android.os.Build;
import android.os.PowerManager;
import android.os.StatFs;
import android.system.OsConstants;
import android.util.Log;
import android.view.Display;
import android.view.WindowManager;
import android.widget.Toast;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.lang.ref.WeakReference;
import java.nio.charset.StandardCharsets;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

/** User-requested snapshots of existing logs; no periodic tracing or performance counters. */
public final class ImportDiagnostics {
    private static final int LOG_TAIL_BYTES = 192 * 1024;
    private static final int ACCESS_LOG_BYTES = 512 * 1024;
    private static final int SETTINGS_BYTES = 256 * 1024;
    // The settings that say what the game was doing when it last ran. The allowlist leaves out the
    // player's own addresses ([multiplayer] peers are VPN IPs and hostnames) and everything else the
    // file holds; a report is meant for a public issue.
    private static final String[][] SETTINGS_ALLOWLIST = {
        { "debug", "gpu_driver" }, { "debug", "log_level" }, { "debug", "gpu" },
        { "debug", "surface_sync" }, { "debug", "high_accuracy" }, { "debug", "framebuffer_reads" },
        { "debug", "shader_blend" }, { "debug", "validation_layer" },
        { "display", "full_3d" }, { "display", "scale" }, { "display", "frame_rate" },
        { "display", "vsync" }, { "display", "filter" }, { "display", "mipmaps" },
        { "display", "custom_textures" }, { "display", "fps_counter" },
        { "recompiled", "use_recompiled" }, { "recompiled", "jit" },
    };

    private static final AtomicBoolean PREPARING = new AtomicBoolean(false);

    private static final ExecutorService REPORTS =
            Executors.newSingleThreadExecutor(
                    runnable -> {
                        Thread thread = new Thread(runnable, "diagnostic-report");
                        thread.setDaemon(true);
                        return thread;
                    });

    private static final class Snapshot {
        final File file;
        final String body;

        Snapshot(File file, String body) {
            this.file = file;
            this.body = body;
        }
    }

    private ImportDiagnostics() {}

    static File base(Context context) {
        File external = context.getExternalFilesDir(null);
        return external != null ? external : context.getFilesDir();
    }

    static File reportDirectory(Context context) {
        return new File(context.getFilesDir(), "diagnostic-reports");
    }

    public static void note(Context context, String message) {
        Context application = context.getApplicationContext();
        // Native setup calls this on SDL's worker before that process exits.
        if (android.os.Looper.myLooper() == android.os.Looper.getMainLooper()) {
            REPORTS.execute(() -> writeNote(application, message));
        } else {
            writeNote(application, message);
        }
    }

    private static synchronized void writeNote(Context context, String message) {
        File file = new File(base(context), "import-access.log");
        try {
            if (file.length() > ACCESS_LOG_BYTES) new FileOutputStream(file).close();
            try (Writer out =
                    new OutputStreamWriter(
                            new FileOutputStream(file, true), StandardCharsets.UTF_8)) {
                out.write(new Date() + " " + message + "\n");
            }
        } catch (IOException error) {
            Log.e("ImportDiagnostics", "Cannot write diagnostic", error);
        }
    }

    private static String gameLibrary(Context context) throws PackageManager.NameNotFoundException {
        ActivityInfo info =
                context.getPackageManager()
                        .getActivityInfo(
                                new ComponentName(context, GameActivity.class),
                                PackageManager.GET_META_DATA);
        String library = info.metaData != null ? info.metaData.getString("game.library") : null;
        return library != null && library.matches("[A-Za-z0-9._-]+") ? library : "main";
    }

    private static void append(StringBuilder text, File file) {
        if (!file.isFile()) return;
        // the last-modified time tells whether a log outlived the session it describes: a log that
        // stops at the shutdown and one that carries the shutdown's last lines read differently
        text.append("\n--- ").append(file.getName()).append(" (last modified ")
                .append(new Date(file.lastModified())).append(") ---\n");
        try {
            text.append(DiagnosticLog.tail(file, LOG_TAIL_BYTES));
        } catch (IOException error) {
            text.append("Cannot read log: ").append(error).append('\n');
        }
    }

    /** The device's state at export time: screen, memory, storage, battery and thermal headroom. */
    private static void appendEnvironment(StringBuilder text, Context context) {
        text.append("\n--- environment ---\n");
        try {
            WindowManager windowManager = context.getSystemService(WindowManager.class);
            Display display = windowManager != null ? windowManager.getDefaultDisplay() : null;
            if (display != null) {
                Point size = new Point();
                display.getSize(size);
                text.append("Display: ").append(size.x).append('x').append(size.y).append(" at ")
                        .append(format1(display.getRefreshRate())).append(" Hz, ")
                        .append(context.getResources().getDisplayMetrics().densityDpi).append(" dpi\n");
            }
        } catch (RuntimeException error) {
            text.append("Display: unavailable (").append(error).append(")\n");
        }
        try {
            ActivityManager manager = context.getSystemService(ActivityManager.class);
            ActivityManager.MemoryInfo memory = new ActivityManager.MemoryInfo();
            manager.getMemoryInfo(memory);
            text.append("RAM: ").append(memory.totalMem >> 20).append(" MB total, ")
                    .append(memory.availMem >> 20).append(" MB available\n");
        } catch (RuntimeException error) {
            text.append("RAM: unavailable (").append(error).append(")\n");
        }
        try {
            StatFs stats = new StatFs(base(context).getAbsolutePath());
            text.append("Storage: ").append(stats.getAvailableBytes() >> 20).append(" MB available, ")
                    .append(stats.getTotalBytes() >> 20).append(" MB total\n");
        } catch (RuntimeException error) {
            text.append("Storage: unavailable (").append(error).append(")\n");
        }
        try {
            Intent battery = context.registerReceiver(null, new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            if (battery != null) {
                int level = battery.getIntExtra(BatteryManager.EXTRA_LEVEL, -1);
                int scale = battery.getIntExtra(BatteryManager.EXTRA_SCALE, -1);
                int temperature = battery.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, -1);
                int status = battery.getIntExtra(BatteryManager.EXTRA_STATUS, -1);
                text.append("Battery: ").append(level).append('/').append(scale);
                text.append(status == BatteryManager.BATTERY_STATUS_CHARGING
                                || status == BatteryManager.BATTERY_STATUS_FULL
                        ? ", charging"
                        : ", not charging");
                if (temperature > 0)
                    text.append(", ").append(format1(temperature / 10.0)).append(" C");
                text.append('\n');
            }
        } catch (RuntimeException error) {
            text.append("Battery: unavailable (").append(error).append(")\n");
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            try {
                PowerManager power = context.getSystemService(PowerManager.class);
                if (power != null) {
                    int status = power.getCurrentThermalStatus();
                    text.append("Thermal status: ").append(status).append(" (")
                            .append(thermalStatusName(status)).append(")\n");
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                        float headroom = power.getThermalHeadroom(0);
                        // 1.0 is the severe-throttling threshold; 0.0 carries no status of its own,
                        // and a device without the feature answers NaN
                        text.append("Thermal headroom (1.0 = severe throttling): ")
                                .append(Float.isNaN(headroom) ? "unavailable" : format1(headroom))
                                .append('\n');
                    }
                }
            } catch (RuntimeException error) {
                text.append("Thermal: unavailable (").append(error).append(")\n");
            }
        }
    }

    private static String thermalStatusName(int status) {
        switch (status) {
            case PowerManager.THERMAL_STATUS_NONE: return "none";
            case PowerManager.THERMAL_STATUS_LIGHT: return "light";
            case PowerManager.THERMAL_STATUS_MODERATE: return "moderate";
            case PowerManager.THERMAL_STATUS_SEVERE: return "severe";
            case PowerManager.THERMAL_STATUS_CRITICAL: return "critical";
            case PowerManager.THERMAL_STATUS_EMERGENCY: return "emergency";
            case PowerManager.THERMAL_STATUS_SHUTDOWN: return "shutdown";
            default: return "unknown";
        }
    }

    private static String format1(double value) {
        return String.format(Locale.US, "%.1f", value);
    }

    /** The GPU driver packages unpacked into the app's private folder (the ini names the one in use). */
    private static void appendDrivers(StringBuilder text, Context context) {
        text.append("\n--- driver packages ---\n");
        File[] entries = new File(context.getFilesDir(), "driver").listFiles();
        boolean any = false;
        if (entries != null)
            for (File entry : entries)
                if (entry.isDirectory()) {
                    text.append(entry.getName()).append('\n');
                    any = true;
                }
        if (!any)
            text.append("none\n");
    }

    /** Why Android says the app's earlier processes ended: crashes, system kills, ANRs. A freeze that
     *  ended with a reboot leaves no record here, which is itself a signal. The setup's step process
     *  ends by design after every step — it sends SIGKILL to itself, which Android records as
     *  signaled with signal 9 (or, should it ever exit normally, as exit-self) — so only that
     *  identifiable routine exit is left out, before the cap applies; a crash, an ANR or a system
     *  kill during a setup step is a failure too and stays. Every line says which process it is. */
    private static void appendExitReasons(StringBuilder text, Context context) {
        text.append("\n--- previous process exits ---\n");
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
            text.append("not recorded below Android 11\n");
            return;
        }
        try {
            ActivityManager manager = context.getSystemService(ActivityManager.class);
            List<ApplicationExitInfo> exits =
                    manager.getHistoricalProcessExitReasons(context.getPackageName(), 0, 20);
            String stepProcess = context.getPackageName() + ":frontend_step";
            int shown = 0;
            if (exits != null)
                for (ApplicationExitInfo exit : exits) {
                    if (exit == null)
                        continue;
                    if (stepProcess.equals(exit.getProcessName())
                            && ((exit.getReason() == ApplicationExitInfo.REASON_SIGNALED
                                    && exit.getStatus() == OsConstants.SIGKILL)
                                    || exit.getReason() == ApplicationExitInfo.REASON_EXIT_SELF))
                        continue;
                    text.append(new Date(exit.getTimestamp())).append(": ")
                            .append(exit.getProcessName() != null ? exit.getProcessName() : "?")
                            .append(": reason ").append(exit.getReason());
                    if (exit.getReason() == ApplicationExitInfo.REASON_SIGNALED
                            && exit.getStatus() > 0)
                        text.append(", signal ").append(exit.getStatus());
                    if (exit.getDescription() != null)
                        text.append(", ").append(exit.getDescription());
                    text.append('\n');
                    if (++shown == 5)
                        break;
                }
            if (shown == 0)
                text.append("none recorded\n");
        } catch (RuntimeException error) {
            text.append("unavailable (").append(error).append(")\n");
        }
    }

    /** The settings that say what the game was doing, from the allowlist: the file's own addresses
     *  ([multiplayer] peers) and its bindings stay out of a report meant for a public issue. */
    private static void appendSettings(StringBuilder text, Context context, String id) {
        File ini = new File(base(context), id + ".ini");
        if (!ini.isFile())
            return;
        text.append("\n--- ").append(ini.getName()).append(" (allowlisted settings, last modified ")
                .append(new Date(ini.lastModified())).append(") ---\n");
        try {
            String section = "";
            String written = null;
            StringBuilder kept = new StringBuilder();
            for (String line : DiagnosticLog.tail(ini, SETTINGS_BYTES).split("\n")) {
                String trimmed = line.trim();
                if (trimmed.startsWith("[")) {
                    section = trimmed;
                    continue;
                }
                if (trimmed.isEmpty() || trimmed.startsWith(";") || trimmed.startsWith("#"))
                    continue;
                int equals = trimmed.indexOf('=');
                if (equals <= 0)
                    continue;
                String key = trimmed.substring(0, equals).trim().toLowerCase(Locale.US);
                for (String[] allowed : SETTINGS_ALLOWLIST)
                    if (section.equalsIgnoreCase("[" + allowed[0] + "]") && key.equals(allowed[1])) {
                        if (!allowed[0].equals(written)) {
                            kept.append('[').append(allowed[0]).append("]\n");
                            written = allowed[0];
                        }
                        kept.append(trimmed).append('\n');
                    }
            }
            text.append(kept.length() == 0 ? "no allowlisted setting is set\n" : kept);
        } catch (IOException error) {
            text.append("Cannot read settings: ").append(error).append('\n');
        }
    }

    private static Snapshot snapshot(Context context)
            throws IOException, PackageManager.NameNotFoundException {
        StringBuilder text =
                new StringBuilder(
                                context.getApplicationInfo().loadLabel(context.getPackageManager()))
                        .append(" - diagnostic report\n");
        text.append("Package: ").append(context.getPackageName()).append('\n');
        text.append("Version: ")
                .append(
                        context.getPackageManager()
                                .getPackageInfo(context.getPackageName(), 0)
                                .versionName)
                .append('\n');
        text.append("Device: ")
                .append(Build.MANUFACTURER)
                .append(' ')
                .append(Build.MODEL)
                .append('\n');
        text.append("Android: ")
                .append(Build.VERSION.RELEASE)
                .append("\nExported: ")
                .append(new Date())
                .append('\n');
        appendEnvironment(text, context);
        appendDrivers(text, context);
        appendExitReasons(text, context);
        File root = base(context);
        // the game's own name, as the frontend's log folder is named under it (the APKs share this
        // exporter: ss-delta's is ss-delta.ini, utakata's shinobido2.ini)
        String id = gameLibrary(context);
        File gameDir = new File(root, id);
        appendSettings(text, context, id);
        append(text, new File(root, "import-access.log"));
        append(text, new File(root, "setup.log"));
        // The frontend keeps the last five runs: this run's vita3k.log plus the rotated
        // vita3k.1.log to vita3k.4.log, and setup launches rotate them too. A report exported
        // after retries — or after a setup step ran since the failure — can find the session
        // that failed several rotations back, so every retained run goes in, oldest first.
        for (int i = 4; i >= 1; i--)
            append(text, new File(gameDir, "vita3k." + i + ".log"));
        append(text, new File(gameDir, "vita3k.log"));
        String body = text.toString();
        return new Snapshot(DiagnosticStore.create(reportDirectory(context), body), body);
    }

    public static void show(Activity activity) {
        prepare(activity, true);
    }

    public static void share(Activity activity) {
        prepare(activity, false);
    }

    private static void prepare(Activity activity, boolean preview) {
        if (!PREPARING.compareAndSet(false, true)) return;
        WeakReference<Activity> owner = new WeakReference<>(activity);
        Context context = activity.getApplicationContext();
        Toast.makeText(activity, "Preparing diagnostic report...", Toast.LENGTH_SHORT).show();
        REPORTS.execute(
                () -> {
                    try {
                        Snapshot snapshot = snapshot(context);
                        Activity current = owner.get();
                        if (current != null) {
                            current.runOnUiThread(
                                    () -> {
                                        PREPARING.set(false);
                                        if (current.isFinishing() || current.isDestroyed()) return;
                                        if (preview) showSnapshot(current, snapshot);
                                        else shareSnapshot(current, snapshot.file);
                                    });
                        } else {
                            PREPARING.set(false);
                        }
                    } catch (IOException | PackageManager.NameNotFoundException error) {
                        Log.e("ImportDiagnostics", "Cannot create report", error);
                        Activity current = owner.get();
                        if (current != null) {
                            current.runOnUiThread(
                                    () -> {
                                        PREPARING.set(false);
                                        if (!current.isFinishing() && !current.isDestroyed())
                                            Toast.makeText(
                                                            current,
                                                            "Cannot create the diagnostic report",
                                                            Toast.LENGTH_LONG)
                                                    .show();
                                    });
                        } else {
                            PREPARING.set(false);
                        }
                    } catch (RuntimeException error) {
                        PREPARING.set(false);
                        throw error;
                    }
                });
    }

    private static void showSnapshot(Activity activity, Snapshot snapshot) {
        android.widget.TextView text = new android.widget.TextView(activity);
        text.setText(snapshot.body);
        text.setTypeface(Typeface.MONOSPACE);
        text.setTextSize(12);
        text.setTextIsSelectable(true);
        int padding = Math.round(12 * activity.getResources().getDisplayMetrics().density);
        text.setPadding(padding, padding, padding, padding);
        android.widget.ScrollView scroll = new android.widget.ScrollView(activity);
        scroll.addView(text);
        new android.app.AlertDialog.Builder(
                        activity, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle("Diagnostic report")
                .setView(scroll)
                .setPositiveButton("Close", null)
                .setNeutralButton(
                        "Share", (dialog, which) -> shareSnapshot(activity, snapshot.file))
                .show();
    }

    private static void shareSnapshot(Activity activity, File file) {
        Uri uri =
                new Uri.Builder()
                        .scheme("content")
                        .authority(activity.getPackageName() + ".importdiag")
                        .appendPath(file.getName())
                        .build();
        Intent intent = new Intent(Intent.ACTION_SEND).setType("text/plain");
        intent.putExtra(Intent.EXTRA_STREAM, uri);
        intent.putExtra(Intent.EXTRA_SUBJECT, file.getName());
        intent.setClipData(ClipData.newRawUri("Diagnostic report", uri));
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        try {
            activity.startActivity(Intent.createChooser(intent, "Share diagnostic report"));
        } catch (android.content.ActivityNotFoundException error) {
            Toast.makeText(activity, "No application can share this report", Toast.LENGTH_LONG)
                    .show();
        }
    }
}
