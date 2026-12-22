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

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.database.Cursor;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.OpenableColumns;
import android.util.Log;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.Spinner;
import android.widget.TextView;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileReader;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;

/**
 * The game's setup on the device (ss-delta D27, 09-android): the player picks their own dump, and the app
 * builds the game from it as the desktop setups do. The steps, each started when the one before
 * succeeded, and remembered across restarts (a failed one can be tried again):
 *
 *   firmware   Sony's firmware downloaded (BuildService: android-setup.py firmware)
 *   install    the firmware, then the picked dump installed (FrontendStepActivity: the front end's
 *              --install-firmware, --install-content)
 *   check      the installed eboot.bin is a version the port supports (android-setup.py check)
 *   dump       the game run briefly to write its modules (the front end's --dump-elfs)
 *   build      the modules recompiled and compiled (android-setup.py build; minutes, in a foreground
 *              service the player may leave)
 *
 * SetupActivity opens it while the game isn't built here, or when the modules were built by an older
 * version of the native build inputs (android-build.json's stamp). Once the game is
 * built, the launcher's "Add an add-on" shortcut opens it for one more step on its own:
 *
 *   add-on     an add-on (DLC) or a rePatch mod (a .zip) the player picks installed into the game built
 *              here (the front end's --install-content), with nothing built again
 */
public class BuildActivity extends Activity {
    private static final String TAG = "BuildActivity";
    private static final String PREFS = "build";
    private static final String KEY_STEP = "step", KEY_PARTS = "parts", KEY_ADDON = "addon";
    static final String EXTRA_ADD_ADDON = "add_addon";
    private static final int REQUEST_PICK_PART = 1, REQUEST_PICK_LICENSE = 2, REQUEST_STEP = 3,
        REQUEST_PICK_ADDON = 4, REQUEST_PICK_ADDON_LICENSE = 5, REQUEST_PICK_FIRMWARE = 6;

    /**
     * Firmware 3.74 as the kit's fetch-firmware.py pins it: name, size, SHA-256. A PUP the player has is
     * known by its content, whatever its name, and copied into the firmware step's folder under that
     * name; the step then takes it instead of downloading it (fetch-firmware.py keeps a file that has the
     * right size and hash). The one not given still comes from Sony.
     */
    private static final String[][] FIRMWARE_FILES = {
        { "PSVUPDAT.PUP", "133834240", "6ef6dc8da6db026f28647713e473486d770087a605c52a8d751bfca7478386cf" },
        { "PSP2UPDAT.PUP", "56768512", "f372d306a7f2711125bea29aa75cbcb1eb19724e9648478fba07b8d655b37344" },
    };

    private static final int PICK = 0, FIRMWARE = 1, INSTALL_FIRMWARE = 2, INSTALL_GAME = 3, CHECK = 4, DUMP = 5, BUILD = 6,
        INSTALL_ADDON = 7;
    private static final String[] STEP_NAMES = { "", "Getting the firmware", "Installing the firmware",
        "Installing the game", "Checking the game's version", "Running the game to find its code", "Building the native code",
        "Installing the add-on" };
    private static final String[] STEP_KEYS = { "", "download_firmware", "install_firmware",
        "install_game", "check_version", "find_code", "build_native", "install_addon" };
    private SetupLanguage language;
    private Spinner languagePicker;

    static volatile boolean visible = false;

    private final Handler main = new Handler(Looper.getMainLooper());
    private TextView partsView, firmwareView, stepView, hintView, errorView, logView;
    private ProgressBar progressBar;
    private final List<View> formViews = new ArrayList<>(); // the intro and the file picking: hidden while setting up
    private Button addButton, licenseButton, clearButton, firmwareButton, buildButton, retryButton, playButton, startOverButton, addonButton, driverButton;
    private Button englishButton;
    private volatile String importing; // the firmware file being read and checked (null: none)
    private String firmwareReport = ""; // what the last firmware files picked turned out to be
    private ScrollView logScroll;
    private int step;
    private JSONArray parts;
    private JSONObject addon; // the add-on being installed (INSTALL_ADDON): uri, name, license
    private String notice; // what the last add-on step did, shown while the game is built
    private long serviceGeneration = -1; // the BuildService command this screen waits for
    private boolean rebuild; // the game is installed and its modules dumped: only the build is needed
    private JSONObject game; // game.json
    private boolean waitingForStep = false;

    // --- whether the game needs setting up --------------------------------------------------------

    static File gameDir(Context context) {
        File base = context.getExternalFilesDir(null);
        return base != null ? base : context.getFilesDir();
    }

    /** The native build inputs and the runtime ABI expected by this APK. */
    static String stamp(Context context) {
        JSONObject tools = new JSONObject();
        try (InputStream in = context.getAssets().open("buildtools.json")) {
            tools = new JSONObject(new String(readAll(in), StandardCharsets.UTF_8));
        } catch (Exception e) {
            Log.w(TAG, "buildtools.json", e);
        }
        long version = 0;
        try {
            version = context.getPackageManager().getPackageInfo(context.getPackageName(), 0).getLongVersionCode();
        } catch (PackageManager.NameNotFoundException e) {
            Log.w(TAG, "version", e);
        }
        return NativeBuildRecord.stamp(tools, context.getString(R.string.native_aot_abi), version);
    }

    /**
     * The game isn't installed or has no native modules; or this app built them and has changed since;
     * or a setup is under way. Modules a PC put there (no android-build.json) are left alone. Never
     * true for an APK without the build tools.
     */
    static boolean needsSetup(Context context) {
        if (!BuildTools.present(context))
            return false;
        if (context.getSharedPreferences(PREFS, MODE_PRIVATE).getInt(KEY_STEP, PICK) != PICK)
            return true;
        File game = gameDir(context);
        boolean installed = false;
        File[] apps = new File(game, "fs/ux0/app").listFiles();
        if (apps != null)
            for (File app : apps)
                installed |= new File(app, "eboot.bin").isFile();
        String[] modules = game.list((dir, name) -> name.startsWith("ssd_aot_") && name.endsWith(".so"));
        if (!installed || modules == null || modules.length == 0)
            return true;
        File record = new File(game, "android-build.json");
        if (!record.isFile())
            return false;
        try (InputStream in = new FileInputStream(record)) {
            JSONObject contents = new JSONObject(new String(readAll(in), StandardCharsets.UTF_8));
            return !NativeBuildRecord.canReuse(game, contents, stamp(context));
        } catch (Exception e) {
            return true;
        }
    }

    /** Advances the persisted step when BuildService finishes a step (even if BuildActivity was destroyed). */
    static void advanceStepFromService(Context context, int completedStep) {
        SharedPreferences prefs = context.getSharedPreferences(PREFS, MODE_PRIVATE);
        if (prefs.getInt(KEY_STEP, PICK) != completedStep)
            return;
        int next = completedStep == BUILD ? PICK : completedStep + 1;
        SharedPreferences.Editor edit = prefs.edit().putInt(KEY_STEP, next);
        if (next == PICK)
            edit.putString(KEY_PARTS, "[]");
        edit.apply();
    }

    // --- the screen ---------------------------------------------------------------------------

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        SharedPreferences prefs = getSharedPreferences(PREFS, MODE_PRIVATE);
        step = prefs.getInt(KEY_STEP, PICK);
        try {
            parts = new JSONArray(prefs.getString(KEY_PARTS, "[]"));
        } catch (Exception e) {
            parts = new JSONArray();
        }
        try {
            addon = prefs.contains(KEY_ADDON) ? new JSONObject(prefs.getString(KEY_ADDON, "{}")) : null;
        } catch (Exception e) {
            addon = null;
        }

        int pad = dp(24);
        LinearLayout column = new LinearLayout(this);
        column.setOrientation(LinearLayout.VERTICAL);
        column.setPadding(0, pad, 0, pad);

        language = new SetupLanguage(this);
        LinearLayout header = new LinearLayout(this);
        header.setGravity(Gravity.CENTER_VERTICAL);
        ImageView icon = new ImageView(this);
        icon.setImageDrawable(getApplicationInfo().loadIcon(getPackageManager()));
        icon.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        LinearLayout.LayoutParams iconSize = new LinearLayout.LayoutParams(dp(54), dp(54));
        iconSize.setMarginEnd(dp(12));
        header.addView(icon, iconSize);
        TextView title = text(tr("native_title", "Set up {game}", "game", gameName()), 26, true);
        title.setTextColor(0xfffff2f4);
        header.addView(title, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1));
        column.addView(header);
        addLanguagePicker(column);
        rebuild = canRebuild();
        TextView intro = text(rebuild
            ? tr("native_rebuild", "This version rebuilds the native code from the installed game. On a fast device it takes about "
                + "{minutes} minutes and temporarily needs 5 GB free. Keep the device charging. Add your dump only to reinstall.",
                "minutes", buildMinutes())
            : tr("native_intro", "Choose your PS Vita game dump (NoNpDrm ZIP, VPK or PKG with work.bin or .rif). ZIP a dumped folder "
                + "first. Add the latest update if needed. DLC and rePatch ZIP mods can also be added later from the app icon’s long-press "
                + "menu. Firmware 3.74 comes from Sony (about 180 MB) or you can supply PSVUPDAT.PUP and PSP2UPDAT.PUP.\n\n"
                + "Build time is about {minutes} minutes on a fast device. Allow about 10 GB free (5 GB is temporary) and keep the "
                + "device charging. Your game files stay on the device.", "minutes", buildMinutes()), 15, false);
        intro.setPadding(0, dp(8), 0, dp(12));
        intro.setTextColor(0xffe3d9df);
        column.addView(intro);
        formViews.add(intro);

        LinearLayout buttons = new LinearLayout(this);
        addButton = button(tr("pick_game", "Add game files…"), v -> pick(REQUEST_PICK_PART));
        licenseButton = button(tr("pick_licence", "Add a licence…"), v -> pick(REQUEST_PICK_LICENSE));
        clearButton = button(tr("clear", "Clear"), v -> {
            parts = new JSONArray();
            save();
            refresh();
        });
        addButtons(buttons, addButton, licenseButton, clearButton);
        column.addView(buttons);
        formViews.add(buttons);

        partsView = text("", 15, false);
        partsView.setPadding(0, dp(8), 0, dp(8));
        column.addView(partsView);

        LinearLayout firmwareRow = new LinearLayout(this);
        firmwareRow.setOrientation(LinearLayout.HORIZONTAL);
        firmwareRow.setGravity(Gravity.CENTER_VERTICAL);
        firmwareRow.setPadding(0, dp(6), 0, 0);
        firmwareButton = button(tr("pick_firmware", "Add firmware files…"), v -> pickFirmware());
        ((LinearLayout.LayoutParams) firmwareButton.getLayoutParams()).topMargin = 0;
        firmwareView = text("", 15, false);
        firmwareRow.addView(firmwareButton);
        firmwareRow.addView(firmwareView, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1));
        column.addView(firmwareRow);
        formViews.add(firmwareRow);

        LinearLayout actions = new LinearLayout(this);
        buildButton = button(tr("build", "Build"), v -> startSetup());
        retryButton = button(tr("retry", "Try again"), v -> {
            BuildService.state.error = null;
            run();
        });
        playButton = button(tr("play", "Play"), v -> play());
        buildButton.setActivated(true);
        retryButton.setActivated(true);
        playButton.setActivated(true);
        startOverButton = button(tr("start_over", "Start over"), v -> {
            step = PICK;
            save();
            synchronized (BuildService.state) {
                BuildService.state.error = null;
            }
            refresh();
        });
        addonButton = button(tr("pick_addon", "Add an add-on or mod…"), v -> pick(REQUEST_PICK_ADDON));
        englishButton = button("English translation…", v -> offerEnglishDownloads());
        addButtons(actions, buildButton, retryButton, playButton, addonButton, englishButton, startOverButton);
        column.addView(actions);

        LinearLayout diagnostics = new LinearLayout(this);
        driverButton = button(tr("install_gpu_driver", "Install GPU driver…"), v -> DriverImport.pick(this));
        addButtons(diagnostics,
            driverButton,
            button(tr("view_diagnostics", "View diagnostics"), v -> ImportDiagnostics.show(this)),
            button(tr("share_diagnostics", "Share diagnostics"), v -> ImportDiagnostics.share(this)));
        column.addView(diagnostics);

        stepView = text("", 18, true);
        stepView.setPadding(0, dp(12), 0, dp(4));
        column.addView(stepView);
        progressBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        progressBar.setIndeterminate(true);
        progressBar.setVisibility(View.GONE);
        LinearLayout.LayoutParams progressLp = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        progressLp.topMargin = dp(4);
        progressLp.bottomMargin = dp(4);
        column.addView(progressBar, progressLp);
        hintView = text("", 14, false);
        hintView.setTextColor(0xffc8c8c8);
        hintView.setPadding(0, dp(2), 0, dp(6));
        hintView.setVisibility(View.GONE);
        column.addView(hintView);
        errorView = text("", 15, false);
        errorView.setTextColor(0xffff6b6b);
        column.addView(errorView);

        logView = new TextView(this);
        logView.setTypeface(Typeface.MONOSPACE);
        logView.setTextSize(TypedValue.COMPLEX_UNIT_SP, 11);
        logView.setTextColor(0xffb0b0b0);
        logScroll = new ScrollView(this);
        logScroll.setFocusable(false); // the gamepad moves between the buttons only
        logScroll.setBackgroundColor(0xff171419);
        logScroll.setPadding(dp(12), dp(8), dp(12), dp(8));
        logScroll.addView(logView);
        LinearLayout.LayoutParams logSize = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, dp(190));
        logSize.topMargin = dp(8);
        column.addView(logScroll, logSize);

        ScrollView page = new ScrollView(this);
        page.setFocusable(false);
        FrameLayout body = new FrameLayout(this);
        body.setPadding(pad, 0, pad, 0);
        int contentWidthDp = Math.max(1, getResources().getConfiguration().screenWidthDp - 48);
        FrameLayout.LayoutParams columnSize = new FrameLayout.LayoutParams(
            dp(Math.min(contentWidthDp, 880)), FrameLayout.LayoutParams.WRAP_CONTENT, Gravity.CENTER_HORIZONTAL);
        body.addView(column, columnSize);
        page.addView(body);
        setContentView(page);
        // if BuildActivity was recreated while BuildService is still running, re-attach to it so completion advances step
        synchronized (BuildService.state) {
            if (BuildService.state.running)
                serviceGeneration = BuildService.state.generation;
            if (step != PICK && BuildService.state.lines.isEmpty())
                loadLogTail(BuildService.state.lines);
        }
        // the app was closed during one of the front end's steps: the player goes on with Try again
        if (step == INSTALL_FIRMWARE || step == INSTALL_GAME || step == DUMP || step == INSTALL_ADDON) {
            synchronized (BuildService.state) {
                if (BuildService.state.error == null)
                    BuildService.state.error = tr("interrupted", "Setup was interrupted. Select Try again to continue.");
            }
        }
        refresh();
        boolean built = step == PICK && !needsSetup(this);
        // Nova offers a download alongside the file picker.
        if (built && !supportsEnglishDownload() && savedInstanceState == null
            && getIntent().getBooleanExtra(EXTRA_ADD_ADDON, false))
            pick(REQUEST_PICK_ADDON);
        // Android 13+: the build's progress notification needs the player's permission (optional: the
        // build runs without it). Asked as the setup screen opens, before anything runs: asked at Build,
        // the system's question stayed in front of the steps that start the game's activity (installing,
        // the module dump), and the setup waited until it was answered (both games' Thor runs)
        if (!built && step == PICK && savedInstanceState == null && Build.VERSION.SDK_INT >= 33
            && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED)
            requestPermissions(new String[] { Manifest.permission.POST_NOTIFICATIONS }, 0);
        // where a gamepad's first press lands (a focus requested before layout, in touch mode, is lost)
        page.post(() -> (built ? addonButton : parts.length() == 0 ? addButton : buildButton).requestFocus());
    }

    @Override
    protected void onResume() {
        super.onResume();
        visible = true;
        main.post(poll);
    }

    @Override
    protected void onPause() {
        super.onPause();
        visible = false;
        main.removeCallbacks(poll);
    }

    private final Runnable poll = new Runnable() {
        @Override
        public void run() {
            onServiceProgress();
            main.postDelayed(this, 500);
        }
    };

    private int dp(int v) {
        return Math.round(v * getResources().getDisplayMetrics().density);
    }

    private String tr(String key, String english, Object... fields) {
        return language.text(key, english, fields);
    }

    private String stepName() {
        return tr(STEP_KEYS[step], STEP_NAMES[step]);
    }

    private void addLanguagePicker(LinearLayout column) {
        if (language.choices().size() <= 2)
            return;
        LinearLayout row = new LinearLayout(this);
        row.setGravity(Gravity.CENTER_VERTICAL);
        TextView label = text(tr("language", "Setup language"), 15, false);
        LinearLayout.LayoutParams labelSize = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        labelSize.setMarginEnd(dp(12));
        row.addView(label, labelSize);
        languagePicker = new Spinner(this, Spinner.MODE_DROPDOWN);
        languagePicker.setPrompt(label.getText());
        languagePicker.setContentDescription(label.getText());
        List<String> choices = language.choices();
        List<String> labels = new ArrayList<>();
        for (String choice : choices)
            labels.add(language.label(choice));
        ArrayAdapter<String> adapter = new ArrayAdapter<>(this, android.R.layout.simple_spinner_item, labels);
        adapter.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item);
        languagePicker.setAdapter(adapter);
        languagePicker.setSelection(choices.indexOf(language.selection()));
        languagePicker.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> view, View item, int position, long id) {
                String choice = choices.get(position);
                if (!choice.equals(language.selection()) && step == PICK && importing == null) {
                    language.select(choice);
                    recreate();
                }
            }

            @Override
            public void onNothingSelected(AdapterView<?> view) {}
        });
        row.addView(languagePicker, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1));
        column.addView(row);
    }

    private void addButtons(LinearLayout row, Button... buttons) {
        boolean narrow = getResources().getConfiguration().screenWidthDp < 560;
        row.setOrientation(narrow ? LinearLayout.VERTICAL : LinearLayout.HORIZONTAL);
        for (Button button : buttons) {
            LinearLayout.LayoutParams params = (LinearLayout.LayoutParams) button.getLayoutParams();
            params.width = narrow ? LinearLayout.LayoutParams.MATCH_PARENT : 0;
            params.weight = narrow ? 0 : 1;
            row.addView(button, params);
        }
    }

    private TextView text(String s, int sp, boolean bold) {
        TextView t = new TextView(this);
        t.setText(s);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
        if (bold)
            t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }

    private Button button(String label, View.OnClickListener onClick) {
        Button b = new Button(this);
        b.setText(label);
        b.setAllCaps(false);
        b.setBackgroundResource(R.drawable.setup_button);
        b.setStateListAnimator(null);
        b.setMinHeight(dp(48));
        b.setPadding(dp(10), dp(8), dp(10), dp(8));
        b.setOnClickListener(onClick);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT);
        lp.setMarginEnd(dp(8));
        lp.topMargin = dp(6);
        b.setLayoutParams(lp);
        return b;
    }

    private void refresh() {
        boolean busy = step != PICK;
        boolean running;
        String error, serviceStep;
        int progressDone, progressTotal;
        long startedAtMs;
        List<String> lines;
        synchronized (BuildService.state) {
            running = BuildService.state.running;
            error = BuildService.state.error;
            serviceStep = BuildService.state.step;
            progressDone = BuildService.state.progressDone;
            progressTotal = BuildService.state.progressTotal;
            startedAtMs = BuildService.state.startedAtMs;
            lines = new ArrayList<>(BuildService.state.lines);
        }
        StringBuilder list = new StringBuilder();
        for (int i = 0; i < parts.length(); i++) {
            JSONObject p = parts.optJSONObject(i);
            list.append(i + 1).append(". ").append(p.optString("name"));
            if (!p.optString("license_name").isEmpty())
                list.append("  (").append(tr("licence", "Licence")).append(": ").append(p.optString("license_name")).append(")");
            list.append('\n');
        }
        String from = tr("files_from", "Selected files") + ":\n";
        if (step == INSTALL_ADDON && addon != null)
            partsView.setText(from + addon.optString("name") + (addon.optString("license_name").isEmpty()
                ? "" : "  (" + tr("licence", "Licence") + ": " + addon.optString("license_name") + ")"));
        else
            partsView.setText(parts.length() == 0 ? tr("no_files", "No files selected yet.") : (busy ? from : "") + list.toString().trim());
        boolean lastIsPkg = parts.length() > 0 && parts.optJSONObject(parts.length() - 1).optString("name").toLowerCase().endsWith(".pkg");
        boolean idle = !busy && importing == null; // (not while a firmware file is being checked)
        if (languagePicker != null)
            languagePicker.setEnabled(idle);
        addButton.setEnabled(idle);
        licenseButton.setEnabled(idle && lastIsPkg);
        clearButton.setEnabled(idle && parts.length() > 0);
        firmwareButton.setEnabled(idle);
        driverButton.setEnabled(!running && !waitingForStep && importing == null);
        buildButton.setEnabled(idle && (parts.length() > 0 || rebuild));
        firmwareView.setText(firmwareStatus());
        // built: Play (or Build, to build again); setting up: the progress, and the files it uses (none
        // for a rebuild after an update)
        boolean built = !busy && !needsSetup(this);
        for (View v : formViews)
            v.setVisibility(busy || built ? View.GONE : View.VISIBLE);
        partsView.setVisibility(step == INSTALL_ADDON ? View.VISIBLE
            : built || (busy && parts.length() == 0) ? View.GONE : View.VISIBLE);
        buildButton.setVisibility(busy ? View.GONE : View.VISIBLE);
        addonButton.setVisibility(built ? View.VISIBLE : View.GONE);
        englishButton.setVisibility(built && supportsEnglishDownload() ? View.VISIBLE : View.GONE);
        boolean stopped = busy && !running && !waitingForStep && error != null;
        retryButton.setVisibility(stopped ? View.VISIBLE : View.GONE);
        startOverButton.setVisibility(busy && !running && !waitingForStep ? View.VISIBLE : View.GONE);
        playButton.setVisibility(View.GONE);
        if (!busy)
            stepView.setText(notice != null ? notice : needsSetup(this) ? "" : tr("built", "The game is built."));
        else if (running && step == BUILD)
            stepView.setText(serviceStep + (startedAtMs > 0 ? "  (" + formatElapsed(SystemClock.elapsedRealtime() - startedAtMs) + ")" : ""));
        else
            stepView.setText(stopped ? tr("step_stopped", "Step stopped: {step}", "step", stepName()) : stepName() + "…");
        boolean activeProgress = busy && (running || waitingForStep) && !stopped;
        progressBar.setVisibility(activeProgress ? View.VISIBLE : View.GONE);
        if (activeProgress) {
            if (running && progressTotal > 0) {
                progressBar.setIndeterminate(false);
                progressBar.setMax(progressTotal);
                progressBar.setProgress(Math.min(progressDone, progressTotal));
            } else {
                progressBar.setIndeterminate(true);
            }
        }
        hintView.setVisibility(busy && !stopped ? View.VISIBLE : View.GONE);
        if (busy && !stopped) {
            if (step == BUILD)
                hintView.setText(tr("build_hint", "Building the native code takes about {minutes} minutes on a fast device. "
                    + "Keep the device charging. You can leave this screen and a notification will tell you when it finishes.",
                    "minutes", buildMinutes()));
            else if (step == DUMP)
                hintView.setText(tr("scan_hint", "The game opens briefly without sound to scan its code, then setup continues automatically."));
            else
                hintView.setText(tr("wait_for_setup", "Please wait. Setup will continue automatically."));
        }
        if (!busy && !needsSetup(this))
            playButton.setVisibility(View.VISIBLE);
        errorView.setText(busy && error != null ? error : "");
        StringBuilder log = new StringBuilder();
        for (int i = Math.max(0, lines.size() - 60); i < lines.size(); i++)
            log.append(lines.get(i)).append('\n');
        logView.setText(log.toString());
        logScroll.setVisibility(lines.isEmpty() ? View.GONE : View.VISIBLE);
        if (!lines.isEmpty())
            logScroll.post(() -> logScroll.fullScroll(View.FOCUS_DOWN));
    }

    private void save() {
        SharedPreferences.Editor edit = getSharedPreferences(PREFS, MODE_PRIVATE).edit().putInt(KEY_STEP, step)
            .putString(KEY_PARTS, parts.toString());
        if (addon != null)
            edit.putString(KEY_ADDON, addon.toString());
        else
            edit.remove(KEY_ADDON);
        edit.apply();
    }

    /** The add-on picked (and, for a pkg, its licence): installed into the game built here. */
    private void startAddon() {
        BuildService.logFile(this).delete();
        synchronized (BuildService.state) {
            BuildService.state.lines.clear();
            BuildService.state.error = null;
        }
        notice = null;
        step = INSTALL_ADDON;
        save();
        run();
    }

    // --- the firmware from the player's own files -----------------------------------------------

    private File firmwareDir() {
        return new File(work(), "firmware");
    }

    /** Which PUPs are here already (put there by a pick, or left by an earlier download), and the last report. */
    private String firmwareStatus() {
        if (importing != null)
            return tr("checking_file", "Checking {name}…", "name", importing);
        List<String> have = new ArrayList<>(), missing = new ArrayList<>();
        for (String[] f : FIRMWARE_FILES) {
            File file = new File(firmwareDir(), f[0]);
            (file.isFile() && file.length() == Long.parseLong(f[1]) ? have : missing).add(f[0]);
        }
        String files = String.join(", ", have);
        String status = have.isEmpty() ? tr("firmware_online", "Firmware will be downloaded from Sony.")
            : missing.isEmpty() ? tr("firmware_ready", "Firmware files ready: {files}.", "files", files)
            : tr("firmware_partial", "Available: {files}. Sony download required: {missing}.",
                "files", files, "missing", String.join(", ", missing));
        return firmwareReport.isEmpty() ? status : firmwareReport + "\n" + status;
    }

    private void pickFirmware() {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true); // both PUPs at once
        startActivityForResult(intent, REQUEST_PICK_FIRMWARE);
    }

    /** The size the picker reports, or -1. */
    private long documentSize(Uri uri) {
        try (Cursor c = getContentResolver().query(uri, new String[] { OpenableColumns.SIZE }, null, null, null)) {
            if (c != null && c.moveToFirst() && !c.isNull(0))
                return c.getLong(0);
        } catch (Exception e) {
            Log.w(TAG, "size", e);
        }
        return -1;
    }

    /**
     * Whether a picked file can still be opened: one deleted or moved since it was picked stays in the list
     * (the steps are remembered across restarts) and would fail the front end's install with a line only its
     * log explains (#6). Said in the log and left out before the install runs.
     */
    private boolean readable(Uri uri) {
        try (InputStream in = getContentResolver().openInputStream(uri)) {
            return in != null;
        } catch (Exception e) {
            return false;
        }
    }

    /**
     * Reads each file picked (through the picker's grant, as the dump is read), hashing it as it is copied,
     * and keeps it under its firmware name when its size and SHA-256 are one of FIRMWARE_FILES'. On a
     * thread of its own: the two files take a few seconds.
     */
    private void importFirmware(List<Uri> uris) {
        File dir = firmwareDir();
        new Thread(() -> {
            List<String> report = new ArrayList<>();
            for (Uri uri : uris) {
                String name = displayName(uri);
                long size = documentSize(uri);
                boolean known = size < 0;
                for (String[] f : FIRMWARE_FILES)
                    known |= size == Long.parseLong(f[1]);
                if (!known) {
                    report.add(tr("firmware_invalid", "{name} is not a recognized 3.74 firmware file (PSVUPDAT.PUP or PSP2UPDAT.PUP).",
                        "name", name));
                    continue;
                }
                importing = name;
                main.post(this::refresh);
                File part = new File(dir, "picked.part");
                try {
                    if (!dir.isDirectory() && !dir.mkdirs())
                        throw new java.io.IOException("can't create " + dir);
                    java.security.MessageDigest sha = java.security.MessageDigest.getInstance("SHA-256");
                    long read = 0;
                    try (InputStream in = getContentResolver().openInputStream(uri);
                         java.io.OutputStream out = new java.io.FileOutputStream(part)) {
                        if (in == null)
                            throw new java.io.IOException("no data");
                        byte[] buffer = new byte[1 << 20];
                        for (int n; (n = in.read(buffer)) > 0;) {
                            sha.update(buffer, 0, n);
                            out.write(buffer, 0, n);
                            read += n;
                        }
                    }
                    StringBuilder digest = new StringBuilder();
                    for (byte b : sha.digest())
                        digest.append(String.format("%02x", b));
                    String match = null;
                    for (String[] f : FIRMWARE_FILES)
                        if (read == Long.parseLong(f[1]) && digest.toString().equals(f[2]))
                            match = f[0];
                    if (match == null) {
                        part.delete();
                        report.add(tr("firmware_invalid", "{name} is not a recognized 3.74 firmware file (PSVUPDAT.PUP or PSP2UPDAT.PUP).",
                            "name", name));
                        continue;
                    }
                    File dest = new File(dir, match);
                    dest.delete();
                    if (!part.renameTo(dest))
                        throw new java.io.IOException("can't rename it to " + dest);
                    report.add(tr("firmware_checked", "Verified {name} as {file}.", "name", name, "file", match));
                } catch (Exception e) {
                    part.delete();
                    report.add(tr("file_read_failed", "Could not read {name}: {detail}", "name", name, "detail", e.getMessage()));
                    Log.w(TAG, "firmware " + name, e);
                }
            }
            main.post(() -> {
                importing = null;
                firmwareReport = String.join("\n", report);
                refresh();
                buildButton.requestFocus();
            });
        }).start();
    }

    // --- picking the dump ---------------------------------------------------------------------

    private void pick(int request) {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        startActivityForResult(intent, request);
    }

    private String displayName(Uri uri) {
        try (Cursor c = getContentResolver().query(uri, new String[] { OpenableColumns.DISPLAY_NAME }, null, null, null)) {
            if (c != null && c.moveToFirst() && c.getString(0) != null)
                return c.getString(0);
        } catch (Exception e) {
            Log.w(TAG, "name", e);
        }
        return uri.getLastPathSegment();
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQUEST_STEP) {
            waitingForStep = false;
            int code = data != null ? data.getIntExtra(FrontendStepActivity.EXTRA_EXIT_CODE, -1) : -1;
            BuildService.append(this, STEP_NAMES[step] + ": exit " + code);
            if (step == INSTALL_ADDON && resultCode == RESULT_OK && code == 0) {
                // the game stays as it was built: back to Play, with what was installed
                notice = tr("addon_installed", "Add-on installed: {name}.", "name",
                    addon != null ? addon.optString("name") : tr("addon", "Add-on"));
                addon = null;
                step = PICK;
                save();
                refresh();
                playButton.requestFocus();
                return;
            }
            if (resultCode == RESULT_OK && code == 0) {
                step++;
                save();
                run();
            } else {
                // the front end's own words for what failed (a licence for other content, ss-delta #25),
                // when it left them beside its log
                String why = stepError();
                if (!why.isEmpty())
                    BuildService.append(this, why);
                synchronized (BuildService.state) {
                    String log = game().optString("id") + "/vita3k.log";
                    BuildService.state.error = tr("native_failed", "{step} failed. See {log}.", "step", stepName(), "log", log)
                        + (why.isEmpty() ? "" : "\n" + why);
                }
                refresh();
            }
            return;
        }
        if (requestCode == REQUEST_PICK_FIRMWARE) {
            List<Uri> uris = new ArrayList<>();
            if (resultCode == RESULT_OK && data != null) {
                if (data.getClipData() != null)
                    for (int i = 0; i < data.getClipData().getItemCount(); i++)
                        uris.add(data.getClipData().getItemAt(i).getUri());
                else if (data.getData() != null)
                    uris.add(data.getData());
            }
            if (!uris.isEmpty())
                importFirmware(uris);
            return;
        }
        boolean picked = resultCode == RESULT_OK && data != null && data.getData() != null;
        // a pkg add-on's licence not given: installed anyway, with the licence the game's install left
        // (the front end says when there is none)
        if (requestCode == REQUEST_PICK_ADDON_LICENSE && !picked && addon != null) {
            startAddon();
            return;
        }
        if (!picked)
            return;
        Uri uri = data.getData();
        try {
            getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (SecurityException e) {
            Log.w(TAG, "no persistable permission for " + uri, e);
        }
        try {
            if (requestCode == REQUEST_PICK_ADDON) {
                addon = new JSONObject().put("uri", uri.toString()).put("name", displayName(uri));
                if (addon.optString("name").toLowerCase(java.util.Locale.ROOT).endsWith(".pkg")) {
                    // a pkg needs its licence: the picker again, for its work.bin or .rif
                    notice = tr("addon_licence", "Select the licence for {name} (work.bin or .rif).", "name", addon.optString("name"));
                    refresh();
                    pick(REQUEST_PICK_ADDON_LICENSE);
                } else
                    startAddon();
                return;
            } else if (requestCode == REQUEST_PICK_ADDON_LICENSE && addon != null) {
                addon.put("license", uri.toString()).put("license_name", displayName(uri));
                startAddon();
                return;
            } else if (requestCode == REQUEST_PICK_PART) {
                String name = displayName(uri);
                boolean twice = false;
                for (int i = 0; i < parts.length(); i++)
                    twice |= uri.toString().equals(parts.optJSONObject(i).optString("uri"));
                if (twice)
                    BuildService.append(this, name + " is already in the list.");
                else
                    parts.put(new JSONObject().put("uri", uri.toString()).put("name", name));
            } else if (requestCode == REQUEST_PICK_LICENSE && parts.length() > 0) {
                JSONObject last = parts.getJSONObject(parts.length() - 1);
                last.put("license", uri.toString()).put("license_name", displayName(uri));
            }
        } catch (Exception e) {
            Log.e(TAG, "parts", e);
        }
        save();
        refresh();
        buildButton.requestFocus();
    }

    // --- the steps ----------------------------------------------------------------------------

    private void startSetup() {
        // (the notification permission was asked when the screen opened: never here, where its dialog would
        // hold up the steps)
        BuildService.logFile(this).delete();
        synchronized (BuildService.state) {
            BuildService.state.lines.clear();
            BuildService.state.error = null;
        }
        // after an app update, the installed game and its dumped modules are still here: the build alone
        step = parts.length() == 0 && rebuild ? BUILD : FIRMWARE;
        save();
        run();
    }

    private File work() {
        return new File(getFilesDir(), "setup-work");
    }

    /** Starts the current step. */
    private void run() {
        synchronized (BuildService.state) {
            BuildService.state.error = null;
        }
        File game = gameDir(this);
        switch (step) {
        case FIRMWARE:
            service(new String[] { "firmware", work().getPath() });
            break;
        case INSTALL_FIRMWARE: {
            File fw = new File(work(), "firmware");
            frontend(new String[] { "--install-firmware", new File(fw, "PSVUPDAT.PUP").getPath(),
                "--install-firmware", new File(fw, "PSP2UPDAT.PUP").getPath() });
            break;
        }
        case INSTALL_GAME: {
            List<String> args = new ArrayList<>();
            List<String> given = new ArrayList<>();
            JSONArray kept = new JSONArray();
            for (int i = 0; i < parts.length(); i++) {
                JSONObject p = parts.optJSONObject(i);
                String uri = p.optString("uri"), licence = p.optString("license");
                if (!readable(Uri.parse(uri)) || (!licence.isEmpty() && !readable(Uri.parse(licence)))) {
                    BuildService.append(this, p.optString("name") + (licence.isEmpty() ? ""
                        : " (its licence, " + p.optString("license_name") + ")")
                        + " is no longer on the phone: left out of the install; pick it again if you need it.");
                    continue;
                }
                if (given.contains(uri))
                    continue; // the same file picked twice: installed once
                given.add(uri);
                kept.put(p);
                args.add("--install-content");
                args.add(uri);
                if (!licence.isEmpty()) {
                    args.add("--license");
                    args.add(licence);
                }
            }
            if (kept.length() != parts.length()) {
                parts = kept;
                save();
            }
            if (args.isEmpty()) {
                // nothing left to install: back to the picker, the log above saying why
                step = PICK;
                save();
                break;
            }
            frontend(args.toArray(new String[0]));
            break;
        }
        case CHECK:
            service(new String[] { "check", game.getPath() });
            break;
        case DUMP:
            // the first run of the game: on an Adreno, Turnip is offered before it, not only at Play (#25)
            SetupActivity.offerDriver(this, () -> frontend(new String[] { "--dump-elfs", String.valueOf(dumpSeconds()) }));
            break;
        case BUILD:
            service(new String[] { "build", game.getPath(), work().getPath(), BuildTools.toolchain(this).getPath(), "--stamp", stamp(this) });
            break;
        case INSTALL_ADDON: {
            if (addon == null) {
                step = PICK;
                save();
                break;
            }
            List<String> args = new ArrayList<>();
            args.add("--confirm-addons");
            args.add("--setup-language");
            args.add(language.effectiveLanguage());
            args.add("--install-content");
            args.add(addon.optString("uri"));
            if (!addon.optString("license").isEmpty()) {
                args.add("--license");
                args.add(addon.optString("license"));
            }
            frontend(args.toArray(new String[0]));
            break;
        }
        default:
            step = PICK;
            save();
        }
        refresh();
    }

    /** game.json, the tools' zip's first entry (read without unpacking the rest). */
    private JSONObject game() {
        if (game != null)
            return game;
        game = new JSONObject();
        try (java.util.zip.ZipInputStream zip = new java.util.zip.ZipInputStream(getAssets().open("buildtools.zip"))) {
            for (java.util.zip.ZipEntry e; (e = zip.getNextEntry()) != null;)
                if (e.getName().equals("game.json")) {
                    game = new JSONObject(new String(readAll(zip), StandardCharsets.UTF_8));
                    break;
                }
        } catch (Exception e) {
            Log.w(TAG, "game.json", e);
        }
        return game;
    }

    /** How long the build takes on a fast device (game.json android_build_minutes; ss-delta's 15 when absent). */
    private int buildMinutes() {
        return game().optInt("android_build_minutes", 15);
    }

    private String gameName() {
        String name = game().optString("name");
        return !name.isEmpty() ? name : getString(getApplicationInfo().labelRes);
    }

    /** The game is installed here and its modules were dumped: an update needs the build step alone. */
    private boolean canRebuild() {
        File dir = gameDir(this);
        List<String> titles = new ArrayList<>();
        titles.add(game().optString("title_id"));
        JSONArray others = game().optJSONArray("other_title_ids");
        for (int i = 0; others != null && i < others.length(); i++)
            titles.add(others.optString(i));
        for (String title : titles) {
            if (title.isEmpty() || !new File(dir, "fs/ux0/app/" + title + "/eboot.bin").isFile())
                continue;
            String[] dumps = new File(dir, game().optString("id") + "/elfdumps/" + title).list((d, n) -> n.endsWith("_eboot.elf"));
            if (dumps != null && dumps.length > 0)
                return true;
        }
        return false;
    }

    private int dumpSeconds() {
        try (InputStream in = new FileInputStream(new File(BuildTools.root(this), "game.json"))) {
            return new JSONObject(new String(readAll(in), StandardCharsets.UTF_8)).optInt("dump_seconds", 45);
        } catch (Exception e) {
            return 45;
        }
    }

    private void service(String[] args) {
        synchronized (BuildService.state) {
            serviceGeneration = BuildService.state.generation + 1;
        }
        Intent intent = new Intent(this, BuildService.class).putExtra(BuildService.EXTRA_ARGS, args)
            .putExtra(BuildService.EXTRA_TITLE, stepName())
            .putExtra(BuildService.EXTRA_STEP, step);
        startForegroundService(intent);
    }

    private void frontend(String[] args) {
        File error = stepErrorFile();
        if (error.exists() && !error.delete())
            Log.w(TAG, "can't clear " + error);
        BuildService.append(this, "$ front end " + String.join(" ", args));
        waitingForStep = true;
        startActivityForResult(new Intent(this, FrontendStepActivity.class)
            .putExtra("args", args)
            .putExtra(FrontendStepActivity.EXTRA_STEP_LABEL, stepName()), REQUEST_STEP);
    }

    /** A BuildService command this screen started has ended: the next step, or the error. */
    private void onServiceProgress() {
        boolean ended, running;
        int code;
        synchronized (BuildService.state) {
            running = BuildService.state.running;
            if (serviceGeneration < 0 && running)
                serviceGeneration = BuildService.state.generation;
            ended = serviceGeneration >= 0 && BuildService.state.generation >= serviceGeneration && !running;
            code = BuildService.state.exitCode;
        }
        // sync if BuildService advanced step in SharedPreferences while this screen was away
        int persistedStep = getSharedPreferences(PREFS, MODE_PRIVATE).getInt(KEY_STEP, PICK);
        if (!running && persistedStep != step) {
            step = persistedStep;
            if (step == PICK)
                parts = new JSONArray();
            serviceGeneration = -1;
            if (step != PICK && !waitingForStep)
                run();
            refresh();
            return;
        }
        if (ended) {
            serviceGeneration = -1;
            if (code == 0) {
                step = step == BUILD ? PICK : step + 1;
                if (step == PICK)
                    parts = new JSONArray(); // built: the dump isn't needed again
                save();
                if (step != PICK)
                    run();
            }
        } else if (serviceGeneration < 0 && step != PICK && !waitingForStep && !running
            && BuildService.state.error == null && (step == FIRMWARE || step == CHECK || step == BUILD)) {
            // reopened while a service step had been under way (the app was closed): start it again
            run();
        }
        refresh();
    }

    private static String formatElapsed(long elapsedMs) {
        long seconds = Math.max(0, elapsedMs / 1000L);
        long minutes = seconds / 60L;
        long rem = seconds % 60L;
        return minutes > 0 ? minutes + "m " + rem + "s" : rem + "s";
    }

    private void loadLogTail(List<String> target) {
        File file = BuildService.logFile(this);
        if (!file.isFile())
            return;
        try (BufferedReader in = new BufferedReader(new FileReader(file))) {
            for (String line; (line = in.readLine()) != null;) {
                target.add(line);
                if (target.size() > 400)
                    target.remove(0);
            }
        } catch (Exception e) {
            Log.w(TAG, "setup.log", e);
        }
    }

    private boolean supportsEnglishDownload() {
        return "re-nova".equals(game().optString("id"));
    }

    private void offerEnglishDownloads() {
        NovaTranslation.Download[] downloads = NovaTranslation.Download.values();
        String[] choices = { "English patch", "Subtitled cutscenes (optional)" };
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
            .setTitle("Download from Arks-Layer")
            .setItems(choices, (dialog, which) -> downloadEnglishContent(downloads[which]))
            .setNegativeButton(android.R.string.cancel, null)
            .show();
    }

    private void downloadEnglishContent(NovaTranslation.Download content) {
        AlertDialog progress = new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
            .setTitle(content.label)
            .setMessage("Downloading and installing from Arks-Layer…")
            .setCancelable(false)
            .show();
        Path gameDir = gameDir(this).toPath();
        Path cache = getCacheDir().toPath();
        new Thread(() -> {
            String result;
            try {
                NovaTranslation.install(gameDir, cache, content);
                result = content.label + " installed. Enable Mods (rePatch) in Settings → Game to use the translation.";
            } catch (IOException e) {
                Log.w(TAG, content.label + " download", e);
                result = "Could not install " + content.label.toLowerCase(java.util.Locale.ROOT) + ". " + e.getMessage();
            }
            String message = result;
            main.post(() -> {
                if (!isFinishing() && !isDestroyed()) {
                    progress.dismiss();
                    notice = message;
                    refresh();
                }
            });
        }, "nova-translation-download").start();
    }

    private void play() {
        startActivity(new Intent(this, SetupActivity.class));
        finish();
    }

    /** The front end's step-error.txt (a line per part that failed), or "" when it left none. */
    private String stepError() {
        File file = stepErrorFile();
        if (!file.isFile())
            return "";
        try (InputStream in = new FileInputStream(file)) {
            return new String(readAll(in), StandardCharsets.UTF_8).trim();
        } catch (Exception e) {
            Log.w(TAG, "can't read " + file, e);
            return "";
        }
    }

    private File stepErrorFile() {
        return new File(new File(gameDir(this), game().optString("id")), "step-error.txt");
    }

    private static byte[] readAll(InputStream in) throws java.io.IOException {
        java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
        byte[] buffer = new byte[8192];
        for (int n; (n = in.read(buffer)) > 0;)
            out.write(buffer, 0, n);
        return out.toByteArray();
    }
}
