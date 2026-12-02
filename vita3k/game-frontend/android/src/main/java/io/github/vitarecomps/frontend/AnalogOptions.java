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

import android.app.AlertDialog;
import android.content.Context;
import android.view.View;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.Spinner;
import android.widget.TextView;

import org.json.JSONObject;

import java.util.ArrayList;
import java.util.List;
import java.util.function.Consumer;

final class AnalogOptions {
    private AnalogOptions() {}

    static AlertDialog show(Context context, boolean left, boolean swipeAvailable, JSONObject value, Consumer<JSONObject> commit) {
        AlertDialog.Builder dialog = new AlertDialog.Builder(context, android.R.style.Theme_DeviceDefault_Dialog_Alert);
        Context themed = dialog.getContext();
        LinearLayout body = new LinearLayout(themed);
        body.setOrientation(LinearLayout.VERTICAL);
        int pad = Math.round(16 * context.getResources().getDisplayMetrics().density);
        body.setPadding(pad, pad, pad, pad);
        ScrollView scroll = new ScrollView(themed);
        scroll.addView(body);
        TextView note = new TextView(themed);
        note.setText("Classic uses the original stick response. Fixed uses the drawn center. "
            + "Floating starts where you touch inside its activation area. "
            + (swipeAvailable ? "Swipe camera hides the stick and turns the camera when a drag starts inside the marked area. " : "")
            + "Buttons and Vita touch spots always take priority.");
        body.addView(note);

        if (value.optInt("visibilityVersion", 0) < 1)
            value.remove("idle");
        TouchLayoutStore.put(value, "visibilityVersion", 1);
        List<Runnable> save = new ArrayList<>();
        List<View> responseViews = new ArrayList<>();
        List<View> stickViews = new ArrayList<>();
        List<View> floatingViews = new ArrayList<>();

        String[] modes = swipeAvailable
            ? new String[] { "Classic", "Fixed", "Floating", "Swipe camera" }
            : new String[] { "Classic", "Fixed", "Floating" };
        Spinner modeSpinner = choice(body, value, save, "mode", "Mode", modes, null);
        number(body, value, save, "activationScale", "Activation area (%)", 150, 100, 300, 100, responseViews);
        number(body, value, save, "margin", "Activation margin (dp)", 24, 0, 80, 1, responseViews);
        number(body, value, save, "radius", "Stick travel radius (dp)", 60, 20, 160, 1, stickViews);
        number(body, value, save, "sx", "X sensitivity (%)", 100, 10, 300, 100, responseViews);
        number(body, value, save, "sy", "Y sensitivity (%)", 100, 10, 300, 100, responseViews);
        number(body, value, save, "dead", "Deadzone (%)", 8, 0, 80, 100, stickViews);
        number(body, value, save, "maximum", "Maximum output (%)", 100, 10, 100, 100, stickViews);
        number(body, value, save, "smoothing", "Smoothing (%)", 0, 0, 100, 100, stickViews);
        choice(body, value, save, "curve", "Response curve", new String[] { "Linear", "Precision", "Fast" }, stickViews);
        choice(body, value, save, "restrict", "Direction lock", new String[] { "360°", "4-way", "8-way", "Horizontal", "Vertical" }, stickViews);
        check(body, value, save, "follow", "Floating base follows finger", false, floatingViews);
        check(body, value, save, "invertX", "Invert X", false, responseViews);
        check(body, value, save, "invertY", "Invert Y", false, responseViews);
        List<View> appearanceViews = new ArrayList<>();
        check(body, value, save, "base", "Show base", true, appearanceViews);
        check(body, value, save, "knob", "Show knob", true, appearanceViews);
        check(body, value, save, "idle", "Show floating stick while idle", false, floatingViews);

        Runnable syncEnabled = () -> {
            int mode = modeSpinner.getSelectedItemPosition();
            setGroupEnabled(responseViews, mode != StickInput.CLASSIC);
            setGroupEnabled(stickViews, mode == StickInput.FIXED || mode == StickInput.FLOATING);
            setGroupEnabled(appearanceViews, mode != StickInput.SWIPE);
            setGroupEnabled(floatingViews, mode == StickInput.FLOATING);
        };
        syncEnabled.run();
        modeSpinner.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int position, long id) {
                syncEnabled.run();
            }

            @Override
            public void onNothingSelected(AdapterView<?> parent) {}
        });

        return dialog.setTitle(left ? "Left stick" : "Right stick")
            .setView(scroll)
            .setPositiveButton("Apply", (d, which) -> {
                for (Runnable action : save)
                    action.run();
                commit.accept(value);
            })
            .setNegativeButton("Cancel", null)
            .show();
    }

    private static void setGroupEnabled(List<View> views, boolean enabled) {
        float alpha = enabled ? 1f : .45f;
        for (View view : views) {
            view.setEnabled(enabled);
            view.setAlpha(alpha);
        }
    }

    private static Spinner choice(LinearLayout body, JSONObject value, List<Runnable> save,
            String key, String name, String[] choices, List<View> group) {
        Context context = body.getContext();
        TextView label = new TextView(context);
        label.setText(name);
        body.addView(label);
        Spinner spinner = new Spinner(context);
        spinner.setAdapter(new ArrayAdapter<>(context, android.R.layout.simple_spinner_dropdown_item, choices));
        int selected = value.optInt(key, 0);
        spinner.setSelection(selected >= 0 && selected < choices.length ? selected : 0);
        body.addView(spinner);
        if (group != null) {
            group.add(label);
            group.add(spinner);
        }
        save.add(() -> TouchLayoutStore.put(value, key, spinner.getSelectedItemPosition()));
        return spinner;
    }

    private static void number(LinearLayout body, JSONObject value, List<Runnable> save,
            String key, String name, int fallback, int min, int max, float scale, List<View> group) {
        TextView text = new TextView(body.getContext());
        SeekBar slider = new SeekBar(body.getContext());
        slider.setMax(max - min);
        double stored = value.optDouble(key, fallback / scale) * scale;
        int position = Double.isFinite(stored) ? (int) Math.round(Math.max(min, Math.min(max, stored))) : fallback;
        slider.setProgress(position - min);
        text.setText(name + " — " + position);
        body.addView(text);
        body.addView(slider);
        if (group != null) {
            group.add(text);
            group.add(slider);
        }
        slider.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar view, int progress, boolean user) {
                text.setText(name + " — " + (progress + min));
            }

            @Override
            public void onStartTrackingTouch(SeekBar view) {}

            @Override
            public void onStopTrackingTouch(SeekBar view) {}
        });
        save.add(() -> TouchLayoutStore.put(value, key, (slider.getProgress() + min) / scale));
    }

    private static void check(LinearLayout body, JSONObject value, List<Runnable> save,
            String key, String name, boolean fallback, List<View> group) {
        CheckBox check = new CheckBox(body.getContext());
        check.setText(name);
        check.setChecked(value.optBoolean(key, fallback));
        body.addView(check);
        if (group != null)
            group.add(check);
        save.add(() -> TouchLayoutStore.put(value, key, check.isChecked()));
    }
}
