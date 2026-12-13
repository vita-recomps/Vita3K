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
import android.content.Intent;
import android.graphics.Typeface;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.Process;
import android.os.SystemClock;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.RelativeLayout;
import android.widget.TextView;

import org.libsdl.app.SDLActivity;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/**
 * One of the front end's own setup steps, run as the desktop setup runs the executable (ss-delta D27):
 * --install-firmware PUP, --install-content dump [--license ...], --dump-elfs seconds. Started for a
 * result with the "args" string array, as GameActivity takes it; the result code is the front end's
 * exit code (RESULT_OK for 0, else RESULT_FIRST_USER + code), and the "exit_code" extra holds it.
 *
 * It runs in a process of its own (the manifest's :frontend_step), which ends with the step: the
 * front end keeps state in static objects and is never run twice in one process.
 */
public class FrontendStepActivity extends GameActivity {
    private static final String TAG = "FrontendStep";
    private static final byte[] COMPLETED_STEP_SUMMARY =
            "frontend-step-completed".getBytes(StandardCharsets.US_ASCII);
    public static final String EXTRA_EXIT_CODE = "exit_code";
    public static final String EXTRA_STEP_LABEL = "step_label";
    // picked files up to this size (licences, a small mod) are copied into the cache, bigger ones linked
    private static final long SMALL_FILE = 16L * 1024 * 1024;

    // the files the player picked stay open while the step runs
    private final java.util.List<android.os.ParcelFileDescriptor> picked = new java.util.ArrayList<>();
    private final Handler overlayHandler = new Handler(Looper.getMainLooper());
    private Runnable countdownTick;
    private volatile boolean completedSuccessfully;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        attachSetupOverlay();
    }

    /**
     * Covers SDL's surface with a setup status overlay while the step runs: on desktop, --dump-elfs
     * uses a hidden window, whereas Android needs a visible SurfaceView for Vulkan. Without an
     * overlay, --dump-elfs looked like the full game launching silently and quitting after 45 s
     * (ss-delta #51), and --install-content looked like a blank black screen.
     */
    private void attachSetupOverlay() {
        if (mLayout == null)
            return;
        String[] rawArgs = getIntent() != null ? getIntent().getStringArrayExtra("args") : null;
        String stepLabel = getIntent() != null ? getIntent().getStringExtra(EXTRA_STEP_LABEL) : null;
        int dumpSeconds = parseDumpSeconds(rawArgs);
        SetupLanguage language = new SetupLanguage(this);

        String heading;
        String detail;
        if (dumpSeconds > 0) {
            heading = language.text("scan_code", "Scanning the game’s code");
            detail = language.text("scan_detail", "The game runs without sound while setup scans its code. "
                + "Setup will then build the native code automatically. Leave the app open.");
        } else if (hasArg(rawArgs, "--install-firmware")) {
            heading = language.text("install_firmware", "Installing firmware");
            detail = language.text("wait_for_setup", "Please wait. Setup will continue automatically.");
        } else if (hasArg(rawArgs, "--install-content")) {
            heading = stepLabel != null && !stepLabel.isEmpty() ? stepLabel : language.text("install_game", "Installing the game");
            detail = language.text("wait_for_setup", "Please wait. Setup will continue automatically.");
        } else if (hasArg(rawArgs, "--import-save")) {
            heading = language.text("import_save", "Importing Vita save");
            detail = language.text("please_wait", "Please wait.");
        } else {
            heading = stepLabel != null && !stepLabel.isEmpty() ? stepLabel : language.text("setup", "Setup");
            detail = language.text("please_wait", "Please wait.");
        }

        int pad = Math.round(32 * getResources().getDisplayMetrics().density);
        LinearLayout overlay = new LinearLayout(this);
        overlay.setOrientation(LinearLayout.VERTICAL);
        overlay.setGravity(Gravity.CENTER);
        overlay.setPadding(pad, pad, pad, pad);
        overlay.setBackgroundColor(0xE6141414);
        // consume touch events so taps never reach the game or open its menus during setup
        overlay.setClickable(true);
        overlay.setFocusable(true);

        ProgressBar spinner = new ProgressBar(this);
        spinner.setIndeterminate(true);
        overlay.addView(spinner);

        TextView titleView = new TextView(this);
        titleView.setText(heading);
        titleView.setTextColor(0xFFFFFFFF);
        titleView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 22);
        titleView.setTypeface(Typeface.DEFAULT_BOLD);
        titleView.setGravity(Gravity.CENTER);
        titleView.setPadding(0, Math.round(16 * getResources().getDisplayMetrics().density), 0, 0);
        overlay.addView(titleView);

        TextView countdownView = new TextView(this);
        countdownView.setTextColor(0xFF90CAF9);
        countdownView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 16);
        countdownView.setTypeface(Typeface.DEFAULT_BOLD);
        countdownView.setGravity(Gravity.CENTER);
        countdownView.setPadding(0, Math.round(8 * getResources().getDisplayMetrics().density), 0, 0);
        if (dumpSeconds > 0) {
            overlay.addView(countdownView);
            final long deadline = SystemClock.elapsedRealtime() + dumpSeconds * 1000L;
            countdownTick = new Runnable() {
                @Override
                public void run() {
                    long remaining = (deadline - SystemClock.elapsedRealtime() + 999L) / 1000L;
                    if (remaining > 0) {
                        countdownView.setText(language.text("scan_remaining", "Time remaining: about {seconds} s", "seconds", remaining));
                        overlayHandler.postDelayed(this, 1000);
                    } else {
                        countdownView.setText(language.text("scan_finishing", "Finishing scan…"));
                    }
                }
            };
            countdownTick.run();
        }

        TextView detailView = new TextView(this);
        detailView.setText(detail);
        detailView.setTextColor(0xFFD0D0D0);
        detailView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 15);
        detailView.setGravity(Gravity.CENTER);
        detailView.setPadding(0, Math.round(12 * getResources().getDisplayMetrics().density), 0, 0);
        overlay.addView(detailView);

        mLayout.addView(overlay, new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }

    private static boolean hasArg(String[] args, String flag) {
        if (args == null)
            return false;
        for (String arg : args)
            if (flag.equals(arg))
                return true;
        return false;
    }

    private static int parseDumpSeconds(String[] args) {
        if (args == null)
            return 0;
        for (int i = 0; i + 1 < args.length; i++) {
            if ("--dump-elfs".equals(args[i])) {
                try {
                    return Math.max(0, (int) Math.ceil(Double.parseDouble(args[i + 1])));
                } catch (NumberFormatException ignored) {
                    return 45;
                }
            }
        }
        return 0;
    }

    @Override
    public void configureOnScreenControls(boolean enabled, int size, int opacity, float[] spots, int latchButton, String latchLabel, boolean swipeCameraAvailable) {
        // never show on-screen gameplay controls during setup steps
    }

    @Override
    public boolean dispatchKeyEvent(KeyEvent event) {
        // ignore gamepad/back keys while a setup step runs so they cannot abort or pause it
        return true;
    }

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent event) {
        return true;
    }

    @Override
    public void onBackPressed() {
        // ignore Back while a setup step is running
    }

    /**
     * The step's arguments, with each content:// URI (a file the player picked through Android's file
     * picker) as a path the native code can open: a link in the cache, named with the document's
     * extension (the front end tells a .pkg from a .zip by it), to /proc/self/fd/N of the open file. A
     * 3 GB dump is read in place, never copied; a small file (a licence) is copied there instead.
     */
    @Override
    protected String[] getArguments() {
        String[] args = super.getArguments();
        for (int i = 0; i < args.length; i++) {
            if (!args[i].startsWith("content://"))
                continue;
            android.net.Uri uri = android.net.Uri.parse(args[i]);
            try {
                android.os.ParcelFileDescriptor fd = getContentResolver().openFileDescriptor(uri, "r");
                if (fd == null)
                    continue;
                String name = displayName(uri);
                int dot = name.lastIndexOf('.');
                String extension = dot >= 0 ? name.substring(dot).toLowerCase(java.util.Locale.ROOT) : "";
                // named as the document, so the front end's messages (step-error.txt) name what was
                // picked; one folder per argument keeps two files of the same name apart
                String base = (dot >= 0 ? name.substring(0, dot) : name).replaceAll("[^A-Za-z0-9._ ()\\[\\]-]", "_");
                java.io.File dir = new java.io.File(getCacheDir(), "picked-" + i);
                dir.mkdirs();
                java.io.File[] old = dir.listFiles();
                if (old != null)
                    for (java.io.File f : old)
                        f.delete();
                java.io.File link = new java.io.File(dir, (base.isEmpty() ? "picked" : base) + extension);
                long size = fd.getStatSize();
                if (size >= 0 && size <= SMALL_FILE) {
                    // a licence: copied, as the native code reads it with a stream, which can't take
                    // the descriptor
                    try (java.io.InputStream in = new android.os.ParcelFileDescriptor.AutoCloseInputStream(fd);
                         java.io.OutputStream out = new java.io.FileOutputStream(link)) {
                        byte[] buffer = new byte[64 * 1024];
                        for (int n; (n = in.read(buffer)) > 0;)
                            out.write(buffer, 0, n);
                    }
                    Log.i(TAG, "picked " + name + " (" + size + " bytes) copied to " + link);
                } else {
                    // the native code's FOPEN reads through the descriptor behind the link: opening
                    // the link would open the file again with the app's own permissions, which it
                    // lacks for shared storage on some devices (ss-delta #23)
                    picked.add(fd);
                    android.system.Os.symlink("/proc/self/fd/" + fd.getFd(), link.getPath());
                    Log.i(TAG, "picked " + name + " (" + size + " bytes) as " + link);
                }
                args[i] = link.getPath();
            } catch (Exception e) {
                Log.e(TAG, "can't open " + uri, e);
            }
        }
        return args;
    }

    private String displayName(android.net.Uri uri) {
        try (android.database.Cursor c = getContentResolver().query(uri, new String[] { android.provider.OpenableColumns.DISPLAY_NAME }, null, null, null)) {
            if (c != null && c.moveToFirst() && c.getString(0) != null)
                return c.getString(0);
        } catch (Exception e) {
            Log.w(TAG, "no name for " + uri, e);
        }
        String path = uri.getLastPathSegment();
        return path != null ? path : "";
    }

    @Override
    protected void main() {
        String library = getMainSharedObject();
        String function = getMainFunction();
        String[] arguments = getArguments();
        Log.i(TAG, "step: " + String.join(" ", arguments));
        int code;
        try {
            code = SDLActivity.nativeRunMain(library, function, arguments);
        } catch (RuntimeException | LinkageError error) {
            Log.e(TAG, "Native setup launch failed", error);
            ImportDiagnostics.note(this, "Native setup launch failed: " + Log.getStackTraceString(error));
            code = 1;
        }
        Log.i(TAG, "step ended with " + code);
        // set before SDL's thread calls finish(), which hands the result to the caller
        setResult(code == 0 ? Activity.RESULT_OK : Activity.RESULT_FIRST_USER + code,
            new Intent().putExtra(EXTRA_EXIT_CODE, code));
        completedSuccessfully = code == 0;
    }

    @Override
    protected void onDestroy() {
        if (countdownTick != null)
            overlayHandler.removeCallbacks(countdownTick);
        super.onDestroy();
        if (isFinishing()) {
            // the result is with the system once finish() returned; a fresh process for the next step
            new Handler(Looper.getMainLooper()).postDelayed(this::terminateStepProcess, 300);
        }
    }

    private void terminateStepProcess() {
        // Android can report both deliberate termination and a low-memory kill as SIGKILL.
        // Mark only successful steps immediately before the deliberate kill.
        if (completedSuccessfully && Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                ActivityManager manager = getSystemService(ActivityManager.class);
                if (manager != null)
                    manager.setProcessStateSummary(COMPLETED_STEP_SUMMARY);
            } catch (RuntimeException error) {
                Log.w(TAG, "Cannot record successful setup exit", error);
            }
        }
        Process.killProcess(Process.myPid());
    }

    static boolean hasCompletedStepSummary(byte[] summary) {
        return Arrays.equals(COMPLETED_STEP_SUMMARY, summary);
    }
}
