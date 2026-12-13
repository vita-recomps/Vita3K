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
import android.content.res.ColorStateList;
import android.graphics.Canvas;
import android.graphics.DashPathEffect;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.view.Gravity;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewConfiguration;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.util.ArrayList;
import java.util.List;

import io.github.vitarecomps.frontend.OnScreenControls.LayoutControl;
import io.github.vitarecomps.frontend.OnScreenControls.Stick;

import static io.github.vitarecomps.frontend.OnScreenControls.*;
import static io.github.vitarecomps.frontend.TouchLayoutStore.*;

/** Edits the same overlay the player uses, keeping its draft until Save or Discard. */
final class TouchLayoutEditor {
    private static final int DIALOG_THEME = android.R.style.Theme_DeviceDefault_Dialog_Alert;
    private static final int OPTIONS = 0, GROW = 1, SHRINK = 2;
    private static final String HINT = "Tap to select. Drag to move.";
    private static final String TARGET_HINT = "Tap a point on the Vita screen.";

    private final Context context;
    private final OnScreenControls controls;
    private final ViewGroup parent;
    private final Runnable finish;
    private final float density, touchSlop;
    private final LinearLayout toolbar, actions;
    private final Button move, collapse;
    private final TextView hint;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF startingRect = new RectF();
    private LayoutControl selected;
    private AlertDialog dialog;
    private boolean dirty, bottom, collapsed, pickingTarget, dragging;
    private int pointer = -1, pressedTool = -1;
    private float downX, downY;
    private float[] tools;
    private DashPathEffect dashes;
    private float dashUnit;

    TouchLayoutEditor(Context context, OnScreenControls controls, ViewGroup parent, Runnable finish) {
        this.context = context;
        this.controls = controls;
        this.parent = parent;
        this.finish = finish;
        density = context.getResources().getDisplayMetrics().density;
        touchSlop = ViewConfiguration.get(context).getScaledTouchSlop();

        toolbar = new LinearLayout(context);
        toolbar.setOrientation(LinearLayout.VERTICAL);
        toolbar.setGravity(Gravity.CENTER_HORIZONTAL);
        toolbar.setPadding(dp(4), 0, dp(4), dp(4));
        toolbar.setClickable(true);
        GradientDrawable background = new GradientDrawable();
        background.setColor(0xef18202c);
        background.setCornerRadius(dp(10));
        toolbar.setBackground(background);
        toolbar.setElevation(dp(4));

        HorizontalScrollView scrollRow = new HorizontalScrollView(context);
        scrollRow.setHorizontalScrollBarEnabled(false);
        LinearLayout row = new LinearLayout(context);
        row.setGravity(Gravity.CENTER_VERTICAL);
        scrollRow.addView(row);
        toolbar.addView(scrollRow);
        actions = new LinearLayout(context);
        row.addView(actions);
        button(actions, "Buttons", this::showButtons);
        button(actions, "Reset", this::confirmReset);
        button(actions, "Cancel", this::cancel);
        button(actions, "Save", this::save).setBackground(buttonBackground(0xff294e70));
        move = button(row, "Move down", this::moveToolbar);
        collapse = button(row, "Collapse", this::toggleToolbar);

        hint = new TextView(context);
        hint.setTextColor(0xfff1f3f7);
        hint.setTextSize(13);
        hint.setGravity(Gravity.CENTER);
        hint.setText(controls.layoutReadFailed() ? "Saved layout could not be read. Showing defaults." : HINT);
        toolbar.addView(hint);
        updateToolbar();
        parent.addView(toolbar);
    }

    private Button button(LinearLayout row, String label, Runnable action) {
        Button button = new Button(context);
        button.setText(label);
        button.setTextSize(12);
        button.setAllCaps(false);
        button.setTextColor(0xfff5f7fb);
        button.setMinWidth(dp(44));
        button.setMinimumWidth(dp(44));
        button.setBackground(buttonBackground(0xff2b3745));
        button.setPadding(dp(9), 0, dp(9), 0);
        button.setOnClickListener(v -> action.run());
        LinearLayout.LayoutParams position = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT, dp(44));
        position.setMargins(dp(2), dp(4), dp(2), dp(3));
        row.addView(button, position);
        return button;
    }

    private RippleDrawable buttonBackground(int color) {
        GradientDrawable background = new GradientDrawable();
        background.setColor(color);
        background.setCornerRadius(dp(6));
        return new RippleDrawable(ColorStateList.valueOf(0x40ffffff), background, null);
    }

    private int dp(float size) {
        return Math.round(size * density);
    }

    private void moveToolbar() {
        bottom = !bottom;
        updateToolbar();
    }

    private void toggleToolbar() {
        collapsed = !collapsed;
        updateToolbar();
    }

    private void updateToolbar() {
        RelativeLayout.LayoutParams position = new RelativeLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        position.addRule(RelativeLayout.CENTER_HORIZONTAL);
        position.addRule(bottom ? RelativeLayout.ALIGN_PARENT_BOTTOM : RelativeLayout.ALIGN_PARENT_TOP);
        RectF safe = controls.safeBounds();
        position.topMargin = Math.round(safe.top) + dp(4);
        position.bottomMargin = Math.round(controls.getHeight() - safe.bottom) + dp(4);
        position.leftMargin = Math.round(safe.left);
        position.rightMargin = Math.round(controls.getWidth() - safe.right);
        toolbar.setLayoutParams(position);
        move.setText(bottom ? "Move up" : "Move down");
        collapse.setText(collapsed ? "Show tools" : "Collapse");
        actions.setVisibility(collapsed ? View.GONE : View.VISIBLE);
        move.setVisibility(actions.getVisibility());
        hint.setVisibility(collapsed ? View.GONE : View.VISIBLE);
        if (collapsed)
            toolbar.setPadding(dp(4), 0, dp(4), 0);
        else
            toolbar.setPadding(dp(4), 0, dp(4), dp(4));
    }

    void detach() {
        dismissDialog();
        parent.removeView(toolbar);
    }

    private void cancel() {
        if (!dirty) {
            finish.run();
        } else {
            show(builder().setTitle("Discard touch layout changes?")
                .setPositiveButton("Discard", (d, which) -> finish.run())
                .setNegativeButton("Keep editing", null));
        }
    }

    void back() {
        if (pickingTarget) {
            stopPicking();
        } else if (!dirty) {
            finish.run();
        } else {
            show(builder().setTitle("Save touch layout changes?")
                .setPositiveButton("Save", (d, which) -> save())
                .setNegativeButton("Discard", (d, which) -> finish.run())
                .setNeutralButton("Keep editing", null));
        }
    }

    private void save() {
        if (controls.layoutReadFailed()) {
            show(builder().setTitle("Replace the unreadable touch layout?")
                .setMessage("Saving replaces the stored layout with the controls shown here.")
                .setPositiveButton("Save", (d, which) -> persist())
                .setNegativeButton("Keep editing", null));
        } else {
            persist();
        }
    }

    private void persist() {
        cancelGesture();
        if (controls.saveDraft())
            finish.run();
        else
            notify("Could not save the touch layout. Try again.");
    }

    private void confirmReset() {
        show(builder().setTitle("Reset touch layout?")
            .setMessage("Save to keep the default layout.")
            .setPositiveButton("Reset", (d, which) -> {
                select(null);
                controls.resetDraft();
                dirty = true;
            })
            .setNegativeButton("Keep editing", null));
    }

    private void showButtons() {
        List<String> options = new ArrayList<>();
        List<Runnable> actions = new ArrayList<>();
        option(options, actions, "Add button or combo…", this::addDigital);
        option(options, actions, "Add screen touch button", () -> {
            LayoutControl added = addExtra(0, false, true, .5f, .5f, null, SHAPE_CIRCLE);
            if (added != null)
                startPicking();
        });
        if (selected instanceof OnScreenControls.Button button && !controls.isMenu(button) && !controls.isLatch(button))
            option(options, actions, "Duplicate selected", () -> duplicate(button));
        if (selected != null && !controls.isMenu(selected)) {
            boolean extra = selected instanceof OnScreenControls.Button button && button.slot >= 0;
            option(options, actions, extra ? "Remove selected" : "Hide selected", this::confirmRemove);
        }
        if (selected instanceof OnScreenControls.Button button && button.touchButton)
            option(options, actions, "Set touch target", this::startPicking);
        for (LayoutControl control : controls.editableControls()) {
            if (control.hidden) {
                option(options, actions, "Restore hidden controls…", this::restoreHidden);
                break;
            }
        }
        show(builder().setTitle("Buttons").setItems(options.toArray(new String[0]), (d, which) -> actions.get(which).run()));
    }

    private static void option(List<String> titles, List<Runnable> actions, String title, Runnable action) {
        titles.add(title);
        actions.add(action);
    }

    private void addDigital() {
        String[] names = { "Select", "Start", "Up", "Right", "Down", "Left", "L", "R", "Triangle", "Circle", "Cross", "Square" };
        int[] masks = { SELECT, START, UP, RIGHT, DOWN, LEFT, L1, R1, TRIANGLE, CIRCLE, CROSS, SQUARE };
        // Use a themed context for the dialog's own controls.
        AlertDialog.Builder builder = builder().setTitle("Add button or combo");
        Context themed = builder.getContext();
        LinearLayout content = new LinearLayout(themed);
        content.setOrientation(LinearLayout.VERTICAL);
        content.setPadding(dp(20), 0, dp(20), 0);
        TextView help = new TextView(themed);
        help.setText("Choose one or more Vita buttons. A toggle stays pressed until the next tap or until you leave gameplay.");
        content.addView(help);
        CheckBox toggle = new CheckBox(themed);
        toggle.setText("Toggle on and off");
        content.addView(toggle);
        CheckBox[] checks = new CheckBox[names.length];
        for (int i = 0; i < names.length; i++) {
            checks[i] = new CheckBox(themed);
            checks[i].setText(names[i]);
            content.addView(checks[i]);
        }
        ScrollView scroll = new ScrollView(themed);
        scroll.addView(content);
        dismissDialog();
        AlertDialog addDialog = trackDialog(builder.setView(scroll).setPositiveButton("Add", null)
            .setNegativeButton("Cancel", null).show());
        addDialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
            int mask = 0;
            for (int i = 0; i < masks.length; i++)
                if (checks[i].isChecked())
                    mask |= masks[i];
            if (!validMask(mask)) {
                notify(mask == 0 ? "Choose at least one Vita button." : "Choose only one direction per axis.");
                return;
            }
            if (addExtra(mask, toggle.isChecked(), false, .5f, .5f, null, SHAPE_CIRCLE) != null)
                addDialog.dismiss();
        });
    }

    private LayoutControl addExtra(int mask, boolean toggle, boolean touch, float targetX, float targetY,
            RectF source, int shape) {
        TouchLayoutStore.Extra extra = controls.draft().addExtra(mask, toggle, touch, targetX, targetY);
        if (extra == null) {
            notify("You can add up to " + MAX_EXTRAS + " buttons.");
            return null;
        }
        select(null);
        controls.refreshEditingLayout();
        for (LayoutControl control : controls.editableControls()) {
            if (!control.element.id.equals(extra.id()))
                continue;
            if (source != null)
                controls.position(control, source.centerX() + dp(24), source.centerY() + dp(24),
                    source.width(), source.height(), shape);
            controls.rememberPosition(control);
            select(control);
            dirty = true;
            return control;
        }
        throw new IllegalStateException("Added touch control is missing");
    }

    private void duplicate(OnScreenControls.Button button) {
        int shape = button.shape == DEFAULT_SHAPE ? (button.round ? SHAPE_CIRCLE : RECTANGLE) : button.shape;
        addExtra(button.bit, button.toggle, button.touchButton, button.targetX, button.targetY, button.rect, shape);
    }

    private void confirmRemove() {
        LayoutControl control = selected;
        boolean extra = control instanceof OnScreenControls.Button button && button.slot >= 0;
        String action = extra ? "Remove" : "Hide";
        show(builder().setTitle(action + " " + control.name + "?")
            .setPositiveButton(action, (d, which) -> {
                select(null);
                if (extra)
                    controls.draft().removeExtra(((OnScreenControls.Button) control).slot);
                else
                    controls.draft().setHidden(control.element.id, true);
                controls.refreshEditingLayout();
                dirty = true;
            })
            .setNegativeButton("Cancel", null));
    }

    private void restoreHidden() {
        List<LayoutControl> hidden = new ArrayList<>();
        for (LayoutControl control : controls.editableControls())
            if (control.hidden)
                hidden.add(control);
        String[] names = new String[hidden.size()];
        for (int i = 0; i < names.length; i++)
            names[i] = hidden.get(i).name;
        show(builder().setTitle("Restore hidden controls").setItems(names, (d, which) -> {
            LayoutControl control = hidden.get(which);
            controls.restoreControl(control);
            select(control);
            dirty = true;
        }));
    }

    private void startPicking() {
        pickingTarget = true;
        hint.setText(TARGET_HINT);
        controls.invalidate();
    }

    private void stopPicking() {
        pickingTarget = false;
        select(selected);
    }

    private void pickTarget(float x, float y) {
        int width = controls.getWidth(), height = controls.getHeight();
        if (!TouchTargetMap.inside(x, y, width, height)) {
            notify("Choose a point inside the Vita screen.");
            return;
        }
        OnScreenControls.Button button = (OnScreenControls.Button) selected;
        button.targetX = TouchTargetMap.vitaX(x, width, height);
        button.targetY = TouchTargetMap.vitaY(y, width, height);
        controls.draft().setTarget(button.slot, button.targetX, button.targetY);
        dirty = true;
        stopPicking();
    }

    private void select(LayoutControl control) {
        selected = control;
        pickingTarget = false;
        hint.setText(control == null ? HINT : control.name + "   ·   Drag to move");
        updateTools();
        controls.invalidate();
    }

    void layoutChanged(float unit) {
        if (dashes == null || unit != dashUnit) {
            dashUnit = unit;
            dashes = new DashPathEffect(new float[] { 8 * unit, 6 * unit }, 0);
        }
        updateToolbar();
        updateTools();
    }

    private void updateTools() {
        if (selected == null) {
            tools = null;
            return;
        }
        RectF safe = controls.safeBounds(), rect = selected.rect;
        if (safe.width() <= 0 || safe.height() <= 0) {
            tools = null;
            return;
        }
        tools = EditorGeometry.tools(rect.left - safe.left, rect.top - safe.top,
            rect.right - safe.left, rect.bottom - safe.top, safe.width(), safe.height(), density);
        for (int i = 0; i < 3; i++) {
            tools[2 * i] += safe.left;
            tools[2 * i + 1] += safe.top;
        }
    }

    private int toolAt(float x, float y) {
        if (tools != null)
            for (int i = 0; i < 3; i++) {
                float dx = x - tools[i * 2], dy = y - tools[i * 2 + 1];
                if (dx * dx + dy * dy <= tools[6] * tools[6])
                    return i;
            }
        return -1;
    }

    private LayoutControl controlAt(float x, float y) {
        LayoutControl hit = null;
        float best = Float.MAX_VALUE;
        List<LayoutControl> candidates = controls.editableControls();
        for (int i = candidates.size() - 1; i >= 0; i--) {
            LayoutControl control = candidates.get(i);
            RectF rect = control.rect;
            if (control.hidden || !rect.contains(x, y))
                continue;
            float dx = x - rect.centerX(), dy = y - rect.centerY();
            float distance = dx * dx + dy * dy;
            boolean round = control instanceof Stick || control.shape == SHAPE_CIRCLE
                || (control instanceof OnScreenControls.Button button && button.circular());
            if (round && distance > rect.width() * rect.width() / 4)
                continue;
            if (distance < best) {
                hit = control;
                best = distance;
            }
        }
        return hit;
    }

    boolean onTouch(MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN) {
            pointer = event.getPointerId(0);
            downX = event.getX();
            downY = event.getY();
            if (!pickingTarget) {
                pressedTool = toolAt(downX, downY);
                if (pressedTool < 0) {
                    select(controlAt(downX, downY));
                    if (selected != null)
                        startingRect.set(selected.rect);
                }
                controls.invalidate();
            }
            return true;
        }
        if (action == MotionEvent.ACTION_CANCEL) {
            cancelGesture();
            return true;
        }
        int index = event.findPointerIndex(pointer);
        if (index < 0)
            return true;
        float x = event.getX(index), y = event.getY(index);
        if (action == MotionEvent.ACTION_MOVE && !pickingTarget && pressedTool < 0 && selected != null) {
            float dx = x - downX, dy = y - downY;
            if (dragging || dx * dx + dy * dy > touchSlop * touchSlop) {
                dragging = true;
                controls.position(selected, startingRect.centerX() + dx, startingRect.centerY() + dy,
                    startingRect.width(), startingRect.height(), selected.shape);
            }
        } else if ((action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP)
                && event.getActionIndex() == index) {
            if (pickingTarget)
                pickTarget(x, y);
            else if (pressedTool >= 0 && pressedTool == toolAt(x, y))
                activateTool(pressedTool);
            cancelGesture();
        }
        return true;
    }

    void cancelGesture() {
        if (dragging && selected != null && !selected.rect.equals(startingRect)) {
            controls.rememberPosition(selected);
            dirty = true;
            updateTools();
        }
        dragging = false;
        pointer = pressedTool = -1;
        controls.invalidate();
    }

    private void activateTool(int tool) {
        if (tool == OPTIONS && selected instanceof Stick) {
            boolean left = controls.isLeftStick(selected);
            dismissDialog();
            trackDialog(AnalogOptions.show(context, left, !left && controls.swipeCameraAvailable(), controls.draft().analog(left), value -> {
                controls.draft().setAnalog(left, value);
                controls.refreshEditingLayout();
                dirty = true;
            }));
        } else {
            RectF rect = selected.rect;
            float width = rect.width(), height = rect.height();
            int shape = selected.shape;
            if (tool == OPTIONS) {
                if (selected instanceof OnScreenControls.Button button) {
                    int current = shape == DEFAULT_SHAPE ? (button.round ? SHAPE_CIRCLE : RECTANGLE) : shape;
                    shape = current == RECTANGLE ? SHAPE_CIRCLE : current + 1;
                    height = Math.min(width, height);
                    width = shape == RECTANGLE ? height * 2 : height;
                } else {
                    shape = shape == SHAPE_CIRCLE ? DEFAULT_SHAPE : SHAPE_CIRCLE;
                }
            } else {
                float factor = tool == GROW ? 1.1f : 1 / 1.1f;
                width *= factor;
                height *= factor;
            }
            controls.position(selected, rect.centerX(), rect.centerY(), width, height, shape);
            controls.rememberPosition(selected);
            updateTools();
            dirty = true;
        }
        controls.performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK);
    }

    void draw(Canvas canvas, float[] spots, Stick left, Stick right, float unit) {
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(1.5f * unit);
        paint.setPathEffect(dashes);
        paint.setColor(0xbaffdc79);
        for (int i = 0; i < spots.length; i += 3)
            canvas.drawCircle(spots[i], spots[i + 1], spots[i + 2], paint);
        paint.setColor(0xcc38c7ee);
        drawActivation(canvas, left);
        drawActivation(canvas, right);
        paint.setPathEffect(null);
        if (selected == null)
            return;
        if (selected instanceof OnScreenControls.Button button && button.touchButton)
            drawTarget(canvas, button, unit);
        if (pickingTarget)
            return;
        paint.setColor(0xffffdc79);
        paint.setStrokeWidth(2 * density);
        canvas.drawRoundRect(selected.rect, 8 * density, 8 * density, paint);
        if (!dragging && tools != null)
            drawTools(canvas);
    }

    private void drawActivation(Canvas canvas, Stick stick) {
        if (!stick.hidden && (stick.floatingMode() || stick.swipeMode() || selected == stick))
            canvas.drawCircle(stick.homeX, stick.homeY, stick.reach, paint);
    }

    private void drawTarget(Canvas canvas, OnScreenControls.Button button, float unit) {
        int width = controls.getWidth(), height = controls.getHeight();
        float x = TouchTargetMap.pixelX(button.targetX, width, height);
        float y = TouchTargetMap.pixelY(button.targetY, width, height);
        paint.setColor(0xffff6b6b);
        canvas.drawCircle(x, y, 12 * unit, paint);
        canvas.drawLine(x - 20 * unit, y, x + 20 * unit, y, paint);
        canvas.drawLine(x, y - 20 * unit, x, y + 20 * unit, paint);
    }

    private void drawTools(Canvas canvas) {
        for (int i = 0; i < 3; i++) {
            float x = tools[2 * i], y = tools[2 * i + 1], radius = tools[6];
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(pressedTool == i ? 0xff967b31 : 0xed29323f);
            canvas.drawCircle(x, y, radius, paint);
            paint.setStyle(Paint.Style.STROKE);
            paint.setColor(0xfff5f5f5);
            canvas.drawCircle(x, y, radius - 1, paint);
            float arm = radius * .4f;
            if (i == OPTIONS && selected instanceof Stick) {
                paint.setStyle(Paint.Style.FILL);
                paint.setTextAlign(Paint.Align.CENTER);
                paint.setTextSize(radius * 1.3f);
                canvas.drawText("⚙", x, y - (paint.ascent() + paint.descent()) / 2, paint);
            } else if (i == OPTIONS) {
                canvas.drawRect(x - arm, y - arm, x + arm * .45f, y + arm * .45f, paint);
                canvas.drawCircle(x + arm * .35f, y + arm * .35f, arm * .8f, paint);
            } else {
                canvas.drawLine(x - arm, y, x + arm, y, paint);
                if (i == GROW)
                    canvas.drawLine(x, y - arm, x, y + arm, paint);
            }
        }
        paint.setStyle(Paint.Style.STROKE);
    }

    private AlertDialog.Builder builder() {
        return new AlertDialog.Builder(context, DIALOG_THEME);
    }

    private void dismissDialog() {
        if (dialog != null) {
            AlertDialog current = dialog;
            dialog = null;
            current.dismiss();
        }
    }

    private AlertDialog trackDialog(AlertDialog next) {
        dialog = next;
        next.setOnDismissListener(d -> {
            if (dialog == next)
                dialog = null;
        });
        return next;
    }

    private void show(AlertDialog.Builder builder) {
        dismissDialog();
        trackDialog(builder.show());
    }

    private void notify(String message) {
        Toast.makeText(context, message, Toast.LENGTH_SHORT).show();
    }
}
