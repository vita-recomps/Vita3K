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

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.SystemClock;

import android.view.DisplayCutout;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewConfiguration;
import android.view.WindowInsets;

import org.json.JSONObject;
import org.libsdl.app.SDLActivity;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

/**
 * On-screen controls over the game (ss-delta 09-android, "On-screen controls"), for phones without a
 * gamepad: the Vita's buttons, D-pad and both sticks, plus a button for the frontend's settings menu.
 * What they hold goes to the game through game-frontend/android.cpp (CtrlState::screen_state).
 *
 * The game's own touchscreen keeps working. This view lies over SDL's surface and takes every finger:
 * one that lands on a control is the control's until it lifts; any other is handed to SDL as a touch,
 * exactly as SDLSurface would have (Android gives a view that already holds a finger every further
 * finger inside it, so passing a touch on by declining it would fail while a thumb is on a stick). The
 * game's touch spots (its [touch] bindings' points, such as Soul Sacrifice's Black Rite icon) are kept
 * clear: controls are moved off them, and a finger on one always goes to the game.
 *
 * They hide while a gamepad is used (or is connected when the game starts: a handheld's built-in
 * controls) and come back when the last gamepad is disconnected or the setting is switched on again.
 * A game may ask for a latch button (Profile::screen_latch; ss-delta: LOCK, L for the lock-on): a tap
 * holds its Vita button down until the next tap.
 * Switched off, only the menu button stays, and they all show while the settings menu is open: a phone
 * without a gamepad can always reach the setting again.
 */
public class OnScreenControls extends View {
    // SceCtrlButtons (vita3k/ctrl/include/ctrl/ctrl.h) as the extended functions read them
    static final int SELECT = 0x1, START = 0x8, UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80,
        L1 = 0x400, R1 = 0x800, TRIANGLE = 0x1000, CIRCLE = 0x2000, CROSS = 0x4000, SQUARE = 0x8000;

    // what a finger belongs to
    private static final int OWNER_GAME = 0, OWNER_BUTTONS = 1, OWNER_DPAD = 2, OWNER_LEFT_STICK = 3,
        OWNER_RIGHT_STICK = 4, OWNER_MENU = 5, OWNER_NONE = 6, // none: ignored until it lifts
        OWNER_LATCH = 7;

    // A press reaches the game for at least this long: the game reads the buttons once a frame, and a
    // quick tap could otherwise start and end between two reads (adb's taps did)
    private static final long MIN_PRESS_MS = 70;

    // a game touch spot's radius in the Vita's 960x544 points (**hypothesis**: the Black Rite icon's size)
    private static final float SPOT_RADIUS = 36f;

    private static native void setState(int buttons, float lx, float ly, float rx, float ry);
    private static native void swipeCamera(float dx, float dy, boolean cancel);
    private static native void toggleMenu();

    private static final int SYMBOL_TEXT = 0, SYMBOL_TRIANGLE = 1, SYMBOL_CIRCLE = 2, SYMBOL_CROSS = 3,
        SYMBOL_SQUARE = 4, SYMBOL_MENU = 5, SYMBOL_TOUCH = 10;

    static class LayoutControl {
        final ControlElement element;
        final RectF rect = new RectF();
        final String name;
        final boolean squareGeometry;
        int shape;
        boolean hidden;

        LayoutControl(ControlElement element, String name, boolean squareGeometry) {
            this.element = element;
            this.name = name;
            this.squareGeometry = squareGeometry;
        }
    }

    static final class Button extends LayoutControl {
        final int bit; // 0: the menu button
        final int symbol;
        final String label;
        final int color;
        final boolean round;

        int slot = -1;
        boolean touchButton, touchHeld, touchSent, toggle, toggled;
        float targetX = .5f, targetY = .5f;
        float labelWidth = -1, labelHeight = -1, labelSize;
        float sentTouchX, sentTouchY;
        long touchDownAt;
        int sourceSlot;
        boolean pressed;

        Button(ControlElement element, String name, int symbol, String label, int color, boolean round) {
            super(element, name, false);
            this.bit = element.commandMask;
            this.symbol = symbol;
            this.label = label;
            this.color = color;
            this.round = round;
        }

        boolean circular() {
            return shape == TouchLayoutStore.SHAPE_CIRCLE || (shape == TouchLayoutStore.DEFAULT_SHAPE && round);
        }
    }

    final class Stick extends LayoutControl {
        final StickInput input = new StickInput();
        boolean idle, base, knob;
        float margin, activationScale;
        float homeX, homeY, radius, reach;

        Stick(String id, String name, ControlElement.Type type) {
            super(new ControlElement(id, type, 600, 0), name, true);
        }

        void configure(JSONObject options) {
            int mode = options.optInt("mode", StickInput.CLASSIC);
            int lastMode = this == rightStick && swipeCameraAvailable ? StickInput.SWIPE : StickInput.FLOATING;
            if (mode < StickInput.CLASSIC || mode > lastMode)
                mode = StickInput.CLASSIC;
            margin = option(options, "margin", 24, 0, 80);
            activationScale = option(options, "activationScale", 1.5f, 1, 3);
            input.response = new StickInput.Response(mode, option(options, "radius", 60, 20, 160) * density,
                option(options, "sx", 1, .1f, 3), option(options, "sy", 1, .1f, 3),
                option(options, "dead", .08f, 0, .8f), option(options, "maximum", 1, .1f, 1),
                option(options, "smoothing", 0, 0, 1), options.optInt("curve", 0), options.optInt("restrict", 0),
                options.optBoolean("follow", false), options.optBoolean("invertX", false), options.optBoolean("invertY", false));
            idle = options.optInt("visibilityVersion", 0) >= 1 && options.optBoolean("idle", false);
            base = options.optBoolean("base", true);
            knob = options.optBoolean("knob", true);
            reach = activationReach();
        }

        private float option(JSONObject options, String key, float fallback, float low, float high) {
            float value = (float) options.optDouble(key, fallback);
            return Float.isFinite(value) ? clamp(value, low, high) : fallback;
        }

        void updateGeometry() {
            homeX = rect.centerX();
            homeY = rect.centerY();
            radius = rect.width() / 2;
            reach = activationReach();
        }

        private float activationReach() {
            return input.response.mode() == StickInput.CLASSIC
                ? radius * 1.5f : AnalogActivation.reach(radius, margin, density, activationScale);
        }

        boolean floatingMode() {
            return input.response.mode() == StickInput.FLOATING;
        }

        boolean swipeMode() {
            return input.response.mode() == StickInput.SWIPE;
        }

        boolean region(float px, float py) {
            float dx = px - homeX, dy = py - homeY;
            return dx * dx + dy * dy <= reach * reach;
        }

        void press(int id, float px, float py) {
            if (input.press(id, px, py, homeX, homeY, radius, SystemClock.uptimeMillis()))
                scheduleAnalog();
        }

        void move(float px, float py) {
            if (swipeMode()) {
                if (input.swipe(px, py, touchSlop)) {
                    // A drag across the fitted game width requests a half turn at 100% sensitivity.
                    float countsPerPixel = 3.75f / TouchTargetMap.scale(getWidth(), getHeight());
                    swipeCamera(input.swipeDx * countsPerPixel, input.swipeDy * countsPerPixel, false);
                    swipeCameraUsed = true;
                }
            } else if (input.move(px, py, radius, SystemClock.uptimeMillis()))
                scheduleAnalog();
        }
    }

    private final List<Button> buttons = new ArrayList<>();
    private final Button menu, l, r, select, start;
    private Button latch; // the game's latch button, or null
    private boolean latched; // its Vita button is held

    private final LayoutControl dpadControl = new LayoutControl(
        new ControlElement("dpad", ControlElement.Type.DPAD, 700, 0), "D-pad", true);
    private final RectF dpad = dpadControl.rect;
    private final RectF dpadOuter = new RectF(), dpadHub = new RectF();
    private static final int[] DPAD_BITS = { UP, RIGHT, DOWN, LEFT };
    private int dpadBits;
    private final Stick leftStick = new Stick("left_stick", "Left stick", ControlElement.Type.LEFT_ANALOG);
    private final Stick rightStick = new Stick("right_stick", "Right stick", ControlElement.Type.RIGHT_ANALOG);
    private final InputStateAggregator inputs = new InputStateAggregator(64);
    private final int dpadSource = inputs.register(dpadControl.element);
    private final int leftSource = inputs.register(leftStick.element);
    private final int rightSource = inputs.register(rightStick.element);

    private final TouchInputManager owners = new TouchInputManager(32);

    private boolean enabled; // [controls] on_screen
    private boolean configured; // configure has been called (the game's first call isn't a switch)
    private boolean hiddenByGamepad;
    private boolean settingsMenuOpen;
    private boolean swipeCameraAvailable, swipeCameraUsed;
    private final int touchSlop;
    private int sizePercent = 100;
    private float[] spotPoints = new float[0]; // 960x544 points, x, y pairs
    private float[] spots = new float[0]; // on the screen: x, y, radius triples
    private final RectF safeBounds = new RectF(), scratchBounds = new RectF();
    private float density = 1;
    private float unit = 1; // a dp at the chosen size

    private int sentButtons;
    private int heldButtons; // what the fingers hold now (sentButtons may keep a short press longer)
    private final long[] pressedAt = new long[16]; // when each button bit last went down
    private final Runnable resend = this::send;

    private boolean analogScheduled;
    private final Runnable analogFrame = () -> {
        analogScheduled = false;
        float lx = leftStick.input.x, ly = leftStick.input.y, rx = rightStick.input.x, ry = rightStick.input.y;
        long now = SystemClock.uptimeMillis();
        boolean pending = leftStick.input.tick(now) | rightStick.input.tick(now);
        if (lx != leftStick.input.x || ly != leftStick.input.y || rx != rightStick.input.x || ry != rightStick.input.y) {
            send();
            invalidate();
        }
        if (pending)
            scheduleAnalog();
    };

    private void scheduleAnalog() {
        if (!analogScheduled && editor == null) {
            analogScheduled = true;
            postOnAnimation(analogFrame);
        }
    }

    private float sentLx, sentLy, sentRx, sentRy;

    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint stroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint symbol = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Path path = new Path();
    private final RectF block = new RectF();

    public OnScreenControls(Context context) {
        super(context);
        touchSlop = ViewConfiguration.get(context).getScaledTouchSlop();

        setFocusable(false); // gamepad events stay with SDL's surface
        stroke.setStyle(Paint.Style.STROKE);
        symbol.setStyle(Paint.Style.STROKE);
        symbol.setStrokeCap(Paint.Cap.ROUND);
        symbol.setStrokeJoin(Paint.Join.ROUND);
        text.setColor(Color.WHITE);
        text.setTextAlign(Paint.Align.CENTER);
        text.setTypeface(Typeface.create(Typeface.DEFAULT, Typeface.BOLD));

        // the PlayStation colours of the face buttons' symbols

        buttons.add(builtin(TRIANGLE, SYMBOL_TRIANGLE, "Triangle", null, 0xff40e0b0, true));
        buttons.add(builtin(CIRCLE, SYMBOL_CIRCLE, "Circle", null, 0xffff6b6b, true));
        buttons.add(builtin(CROSS, SYMBOL_CROSS, "Cross", null, 0xff8ab4ff, true));
        buttons.add(builtin(SQUARE, SYMBOL_SQUARE, "Square", null, 0xfff49ad8, true));
        buttons.add(l = builtin(L1, SYMBOL_TEXT, "L", "L", Color.WHITE, false));
        buttons.add(r = builtin(R1, SYMBOL_TEXT, "R", "R", Color.WHITE, false));
        buttons.add(select = builtin(SELECT, SYMBOL_TEXT, "Select", "SELECT", Color.WHITE, false));
        buttons.add(start = builtin(START, SYMBOL_TEXT, "Start", "START", Color.WHITE, false));
        buttons.add(menu = builtin(0, SYMBOL_MENU, "Menu", null, Color.WHITE, true));
        preferences = new TouchLayoutPreferences(context);
        TouchLayoutStore.LoadResult result = preferences.load();
        if (result.status() == TouchLayoutStore.Status.INVALID) {
            layoutReadFailed = true;
        } else {
            savedLayout = result.layout();
        }
        rebuildExtraButtons();
    }

    private Button builtin(int mask, int symbol, String name, String label, int color, boolean round) {
        ControlElement element = new ControlElement(mask == 0 ? "menu" : "button_" + mask,
            mask == 0 ? ControlElement.Type.MENU : ControlElement.Type.BUTTON, mask == 0 ? 1000 : 800, mask);
        Button button = new Button(element, name, symbol, label, color, round);
        button.sourceSlot = inputs.register(element);
        return button;
    }

    /** [controls] from the game (any thread's call is posted here by GameActivity). */
    public void configure(boolean on, int size, int opacity, float[] points, int latchButton, String latchLabel, boolean swipeAvailable) {
        swipeCameraAvailable = swipeAvailable;
        if (latchButton == 0 || latchLabel == null || latchLabel.isEmpty())
            latch = null;
        else if (latch == null || latch.bit != latchButton || !latch.label.equals(latchLabel)) {
            latch = new Button(new ControlElement("lock", ControlElement.Type.BUTTON, 800, latchButton),
                latchLabel, SYMBOL_TEXT, latchLabel, Color.WHITE, false);
            latch.sourceSlot = inputs.register(latch.element);
        }
        if (latch == null)
            latched = false;
        rebuildEditableControls();
        if (on && !enabled && configured)
            hiddenByGamepad = false; // switched on in the settings menu: shown, gamepad or not
        configured = true;
        enabled = on;
        sizePercent = size;
        spotPoints = points != null ? points : new float[0];
        setAlpha(Math.max(0.1f, Math.min(1f, opacity / 100f)));
        if (!controlsShown())
            releaseControls();
        layoutControls();
        invalidate();
    }


    /** Keep the normal navigation controls available in Settings even when the layout hides them. */
    public void setSettingsMenuOpen(boolean open) {
        if (settingsMenuOpen == open)
            return;
        releaseControls();
        settingsMenuOpen = open;
        layoutControls();
        invalidate();
    }

    /** At the first configure: a gamepad is connected (a handheld's built-in controls). */
    public void setHiddenByGamepad(boolean hidden) {
        hiddenByGamepad = hidden;
        if (hidden)
            releaseControls();
        invalidate();
    }

    /** A gamepad's button or stick was used. */
    public void gamepadUsed() {
        if (!hiddenByGamepad)
            setHiddenByGamepad(true);
    }

    /** The last gamepad is gone. */
    public void gamepadsGone() {
        if (hiddenByGamepad)
            setHiddenByGamepad(false);
    }

    // the menu button: unless a gamepad is in use
    private boolean menuButtonShown() {
        return editor != null || !hiddenByGamepad;
    }

    // everything else: switched on, or while the settings menu is open
    private boolean controlsShown() {
        return editor != null || (!hiddenByGamepad && (enabled || settingsMenuOpen));
    }

    /** Everything held is let go (the app leaves the screen, the controls hide). */
    public void releaseControls() {
        syncTouchButtons(true);
        if (swipeCameraUsed) {
            swipeCamera(0, 0, true);
            swipeCameraUsed = false;
        }
        for (Button button : buttons) {
            button.pressed = button.toggled = button.touchHeld = false;
        }
        latched = false;
        if (latch != null)
            latch.pressed = false;
        dpadBits = 0;
        leftStick.input.release();
        rightStick.input.release();
        // Cancel only virtual touch sources; physical controller state is owned by the runtime.
        for (int i = 0; i < owners.size(); i++) {
            if (owners.valueAt(i) == OWNER_GAME)
                SDLActivity.onNativeTouch(owners.deviceAt(i), owners.keyAt(i), MotionEvent.ACTION_CANCEL, owners.xAt(i), owners.yAt(i), 0);
            owners.setValueAt(i, OWNER_NONE);
        }
        clearPendingVirtualInput();
        if (editor != null)
            editor.cancelGesture();
        invalidate();
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldw, int oldh) {
        super.onSizeChanged(w, h, oldw, oldh);
        layoutControls();
    }

    @Override
    public WindowInsets onApplyWindowInsets(WindowInsets insets) {
        WindowInsets result = super.onApplyWindowInsets(insets);
        DisplayCutout cutout = insets.getDisplayCutout();
        insetLeft = cutout != null ? cutout.getSafeInsetLeft() : 0;
        insetTop = cutout != null ? cutout.getSafeInsetTop() : 0;
        insetRight = cutout != null ? cutout.getSafeInsetRight() : 0;
        insetBottom = cutout != null ? cutout.getSafeInsetBottom() : 0;
        layoutControls();
        return result;
    }

    // Phone landscape: L above the D-pad above the left stick on the left, R above the face buttons
    // above the right stick on the right, SELECT and START at the bottom's middle, the menu button at
    // the top's. Sizes in dp, shrunk to fit a short screen.
    private void layoutControls() {
        int w = getWidth(), h = getHeight();
        if (w == 0 || h == 0)
            return;

        density = getResources().getDisplayMetrics().density;
        float safeWidth = Math.max(1, w - insetLeft - insetRight);
        float safeHeight = Math.max(1, h - insetTop - insetBottom);
        float u = Math.min(density * sizePercent / 100f, Math.min(safeHeight / 360f, safeWidth / 420f));
        unit = u;
        float margin = 14 * u;
        safeBounds.set(insetLeft + 2 * u, insetTop + 2 * u, w - insetRight - 2 * u, h - insetBottom - 2 * u);
        float left = insetLeft + margin, right = w - insetRight - margin;
        float top = insetTop + margin, bottom = h - insetBottom - margin;

        l.rect.set(left, top, left + 96 * u, top + 42 * u);
        r.rect.set(right - 96 * u, top, right, top + 42 * u);
        // the latch beside the shoulder button it holds, smaller (ss-delta's lock-on goes with L,
        // Shinobido 2's crouch with R); beside L for any other button
        if (latch != null && latch.bit == R1)
            latch.rect.set(r.rect.left - 88 * u, top + 4 * u, r.rect.left - 12 * u, top + 38 * u);
        else if (latch != null)
            latch.rect.set(l.rect.right + 12 * u, top + 4 * u, l.rect.right + 88 * u, top + 38 * u);

        // the game's touch spots on the screen, where Vita3K draws the picture: 960x544 fitted in the middle

        float scale = TouchTargetMap.scale(w, h);
        spots = new float[spotPoints.length / 2 * 3];
        for (int i = 0, j = 0; i + 1 < spotPoints.length; i += 2, j += 3) {
            spots[j] = TouchTargetMap.pixelX(spotPoints[i] / 960f, w, h);
            spots[j + 1] = TouchTargetMap.pixelY(spotPoints[i + 1] / 544f, w, h);
            spots[j + 2] = SPOT_RADIUS * scale;
        }

        float gap = 6 * u;

        // the sticks in the lower corners, moved straight up (or down) off any spot they cover, so the
        // D-pad and face buttons above them stay in line (Soul Sacrifice's Black Rite icon, lower left)
        float stickRadius = 58 * u;
        leftStick.radius = rightStick.radius = stickRadius;
        leftStick.homeX = left + 70 * u;
        leftStick.homeY = clearVertically(leftStick.homeX, bottom - 70 * u, stickRadius + gap);
        rightStick.homeX = right - 70 * u;
        rightStick.homeY = clearVertically(rightStick.homeX, bottom - 70 * u, stickRadius + gap);

        float dpadHalf = 66 * u;
        float dpadX = left + 70 * u, dpadY = leftStick.homeY - stickRadius - 16 * u - dpadHalf;
        dpad.set(dpadX - dpadHalf, dpadY - dpadHalf, dpadX + dpadHalf, dpadY + dpadHalf);

        float faceRadius = 26 * u, faceOffset = 48 * u;
        float faceX = right - 80 * u, faceY = rightStick.homeY - stickRadius - 12 * u - faceOffset - faceRadius;
        setCircle(buttons.get(0), faceX, faceY - faceOffset, faceRadius); // triangle
        setCircle(buttons.get(1), faceX + faceOffset, faceY, faceRadius); // circle
        setCircle(buttons.get(2), faceX, faceY + faceOffset, faceRadius); // cross
        setCircle(buttons.get(3), faceX - faceOffset, faceY, faceRadius); // square

        float middle = safeBounds.centerX();
        select.rect.set(middle - 96 * u, bottom - 30 * u, middle - 16 * u, bottom);
        start.rect.set(middle + 16 * u, bottom - 30 * u, middle + 96 * u, bottom);
        setCircle(menu, middle, top + 20 * u, 20 * u);
        keepSpotsClear(w, h, margin);
        leftStick.rect.set(leftStick.homeX - stickRadius, leftStick.homeY - stickRadius,
            leftStick.homeX + stickRadius, leftStick.homeY + stickRadius);
        rightStick.rect.set(rightStick.homeX - stickRadius, rightStick.homeY - stickRadius,
            rightStick.homeX + stickRadius, rightStick.homeY + stickRadius);
        applyLayout();
        if (editor != null)
            editor.layoutChanged(unit);
    }

    // a stick's y, moved straight away from each spot whose circle its own (radius) would overlap
    private float clearVertically(float x, float y, float radius) {
        for (int s = 0; s + 2 < spots.length; s += 3) {
            float dx = Math.abs(x - spots[s]), reach = radius + spots[s + 2];
            if (dx >= reach)
                continue;
            float dy = (float) Math.sqrt(reach * reach - dx * dx);
            if (Math.abs(y - spots[s + 1]) < dy)
                y = y <= spots[s + 1] ? spots[s + 1] - dy : spots[s + 1] + dy;
        }
        return y;
    }

    private static void setCircle(Button b, float x, float y, float radius) {
        b.rect.set(x - radius, y - radius, x + radius, y + radius);
    }

    // Each other control that covers a touch spot moves straight away from it until it no longer does,
    // staying on the screen (the sticks were placed so already).
    private void keepSpotsClear(int w, int h, float margin) {
        float gap = 6 * unit;
        for (int pass = 0; pass < 3; pass++) {
            for (int s = 0; s + 2 < spots.length; s += 3) {
                float sx = spots[s], sy = spots[s + 1], sr = spots[s + 2];
                float half = dpad.width() / 2;
                float[] c = pushAway(dpad.centerX(), dpad.centerY(), half * 1.2f, sx, sy, sr + gap);
                float dx = clamp(c[0], margin + half, w - margin - half), dy = clamp(c[1], margin + half, h - margin - half);
                dpad.set(dx - half, dy - half, dx + half, dy + half);
                List<Button> all = new ArrayList<>(buttons);
                if (latch != null)
                    all.add(latch);
                for (Button b : all) {
                    float bw = b.rect.width() / 2, bh = b.rect.height() / 2;
                    c = pushAway(b.rect.centerX(), b.rect.centerY(), Math.max(bw, bh), sx, sy, sr + gap);
                    float bx = clamp(c[0], margin + bw, w - margin - bw), by = clamp(c[1], margin + bh, h - margin - bh);
                    b.rect.set(bx - bw, by - bh, bx + bw, by + bh);
                }
            }
        }
    }

    private static float[] pushAway(float x, float y, float radius, float sx, float sy, float sr) {
        float dx = x - sx, dy = y - sy;
        float distance = (float) Math.hypot(dx, dy);
        float need = radius + sr - distance;
        if (need <= 0)
            return new float[] { x, y };
        if (distance < 0.001f) {
            dx = 0;
            dy = -1;
            distance = 1;
        }
        return new float[] { x + dx / distance * need, y + dy / distance * need };
    }

    private static float clamp(float v, float lo, float hi) {
        return lo > hi ? (lo + hi) / 2 : Math.max(lo, Math.min(hi, v));
    }

    private boolean onSpot(float x, float y) {
        for (int s = 0; s + 2 < spots.length; s += 3)
            if (Math.hypot(x - spots[s], y - spots[s + 1]) <= spots[s + 2])
                return true;
        return false;
    }


    // Digital controls and the game's touch spots take priority over stick activation.
    private int claim(float x, float y) {
        if (!menuButtonShown())
            return OWNER_GAME;
        float slack = 8 * unit;
        if (contains(menu.rect, x, y, slack))
            return OWNER_MENU;
        if (!controlsShown())
            return OWNER_GAME;
        Button hit = buttonAt(x, y, slack);
        if (onSpot(x, y))
            return hit != null && hit.touchButton ? OWNER_BUTTONS : OWNER_GAME;
        if (latch != null && !latch.hidden && contains(latch.rect, x, y, slack))
            return OWNER_LATCH;
        if (hit != null)
            return OWNER_BUTTONS;
        if (!dpadControl.hidden && (dpadControl.shape == TouchLayoutStore.SHAPE_CIRCLE
            ? inCircle(dpad, x, y, slack) : contains(dpad, x, y, slack)))
            return OWNER_DPAD;
        boolean left = !leftStick.hidden && leftStick.region(x, y);
        boolean right = !rightStick.hidden && rightStick.region(x, y);
        if (left && rightStick.input.pointer < 0 && right && leftStick.input.pointer < 0) {
            float lx = x - leftStick.homeX, ly = y - leftStick.homeY;
            float rx = x - rightStick.homeX, ry = y - rightStick.homeY;
            return lx * lx + ly * ly <= rx * rx + ry * ry ? OWNER_LEFT_STICK : OWNER_RIGHT_STICK;
        }
        if (left && leftStick.input.pointer < 0)
            return OWNER_LEFT_STICK;
        if (right && rightStick.input.pointer < 0)
            return OWNER_RIGHT_STICK;
        return left || right ? OWNER_NONE : OWNER_GAME;
    }

    private static boolean inCircle(RectF rect, float x, float y, float slack) {
        float dx = x - rect.centerX(), dy = y - rect.centerY(), radius = rect.width() / 2 + slack;
        return dx * dx + dy * dy <= radius * radius;
    }

    private static boolean contains(RectF rect, float x, float y, float slack) {
        return x >= rect.left - slack && x <= rect.right + slack && y >= rect.top - slack && y <= rect.bottom + slack;
    }


    private Button buttonAt(float x, float y, float slack) {
        Button nearest = null;
        float best = Float.MAX_VALUE;
        for (int i = 0; i < buttons.size(); i++) {
            Button button = buttons.get(i);
            if (button == menu || button.hidden)
                continue;
            if (button.circular() ? inCircle(button.rect, x, y, slack) : contains(button.rect, x, y, slack)) {
                float dx = x - button.rect.centerX(), dy = y - button.rect.centerY();
                float distance = dx * dx + dy * dy;
                if (distance < best) {
                    best = distance;
                    nearest = button;
                }
            }
        }
        return nearest;
    }

    @Override
    public boolean onTouchEvent(MotionEvent event) {
        if (editor != null)
            return editor.onTouch(event);
        int action = event.getActionMasked();
        rememberPointers(event);
        if (action == MotionEvent.ACTION_DOWN)
            owners.clear();
        // hidden, and no finger of ours down: SDL's surface below takes the touches itself
        if (!menuButtonShown() && owners.size() == 0 && action == MotionEvent.ACTION_DOWN)
            return false;

        int index = event.getActionIndex();
        switch (action) {
        case MotionEvent.ACTION_DOWN:
        case MotionEvent.ACTION_POINTER_DOWN: {
            int id = event.getPointerId(index);
            float x = event.getX(index), y = event.getY(index);
            int owner = claim(x, y);
            owners.put(id, owner);
            owners.remember(id, event.getDeviceId(), TouchTargetMap.normalize(x, getWidth()), TouchTargetMap.normalize(y, getHeight()));
            if (owner == OWNER_GAME)
                forward(event, index, MotionEvent.ACTION_DOWN);
            else if (owner == OWNER_MENU) {
                menu.pressed = true;
                performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
                toggleMenu();
            } else if (owner == OWNER_LATCH) {
                latched = !latched;
                latch.pressed = latched;
                performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
            } else if (owner == OWNER_BUTTONS) {
                Button hit = buttonAt(x, y, 8 * unit);
                if (hit != null && hit.toggle) {
                    hit.toggled = !hit.toggled;
                    if (hit.toggled)
                        performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);
                }
            } else if (owner == OWNER_LEFT_STICK)
                leftStick.press(id, x, y);
            else if (owner == OWNER_RIGHT_STICK)
                rightStick.press(id, x, y);
            break;
        }
        case MotionEvent.ACTION_MOVE:
            for (int i = 0; i < event.getPointerCount(); i++) {
                int owner = owners.get(event.getPointerId(i), -1);
                if (owner == OWNER_GAME)
                    forward(event, i, MotionEvent.ACTION_MOVE);
                else if (owner == OWNER_LEFT_STICK)
                    leftStick.move(event.getX(i), event.getY(i));
                else if (owner == OWNER_RIGHT_STICK)
                    rightStick.move(event.getX(i), event.getY(i));
            }
            break;
        case MotionEvent.ACTION_UP:
        case MotionEvent.ACTION_POINTER_UP: {
            int id = event.getPointerId(index);
            int owner = owners.get(id, -1);
            if (owner == OWNER_GAME)
                forward(event, index, MotionEvent.ACTION_UP);
            else if (owner == OWNER_MENU)
                menu.pressed = false;
            else if (owner == OWNER_LEFT_STICK)
                leftStick.input.release();
            else if (owner == OWNER_RIGHT_STICK) {
                if (rightStick.swipeMode())
                    rightStick.move(event.getX(index), event.getY(index));
                rightStick.input.release();
            }
            owners.delete(id);
            break;
        }
        case MotionEvent.ACTION_CANCEL:
            releaseControls();
            owners.clear();
            return true;
        default:
            break;
        }
        updateHeld(event, action);
        return true;
    }

    // the buttons and D-pad directions under the fingers that hold them (a finger slides from one button
    // to the next), the lifting finger left out
    private void updateHeld(MotionEvent event, int action) {
        int lifted = action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP ? event.getActionIndex() : -1;

        int dpadHeld = 0;
        for (Button button : buttons)
            button.touchHeld = false;
        for (int i = 0; i < event.getPointerCount(); i++) {
            if (i == lifted)
                continue;
            int owner = owners.get(event.getPointerId(i), -1);
            float x = event.getX(i), y = event.getY(i);
            if (owner == OWNER_BUTTONS) {
                float slack = action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN ? 8 * unit : 4 * unit;
                Button button = buttonAt(x, y, slack);
                if (button != null && !button.toggle)
                    button.touchHeld = true;
            } else if (owner == OWNER_DPAD) {
                dpadHeld |= dpadDirections(x, y);
            }
        }
        boolean feedback = (dpadHeld & ~dpadBits) != 0;
        for (Button button : buttons) {
            if (button == menu)
                continue;
            boolean pressed = !button.hidden && (button.toggle ? button.toggled : button.touchHeld);
            feedback |= !button.toggle && pressed && !button.pressed;
            button.pressed = pressed;
        }
        dpadBits = dpadHeld;
        if (feedback)
            performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY);

        send();
        invalidate();
    }

    // eight ways: a direction counts when the finger is within 67.5 degrees of it
    private int dpadDirections(float x, float y) {
        return DPadControl.directions(x - dpad.centerX(), y - dpad.centerY(), dpad.width());
    }

    // a finger that isn't on a control: to SDL as a touch, as SDLSurface.onTouch sends it
    private void forward(MotionEvent event, int index, int action) {
        float pressure = Math.min(1f, event.getPressure(index));
        SDLActivity.onNativeTouch(event.getDeviceId(), event.getPointerId(index), action,
            TouchTargetMap.normalize(event.getX(index), getWidth()), TouchTargetMap.normalize(event.getY(index), getHeight()), pressure);
    }

    private void send() {
        long wait = syncTouchButtons(false);
        inputs.beginFrame();
        for (Button b : buttons)
            inputs.update(b.sourceSlot, b.pressed ? b.element.commandMask : 0, false, 0, 0, false, 0, 0);
        if (latch != null)
            inputs.update(latch.sourceSlot, latched ? latch.element.commandMask : 0, false, 0, 0, false, 0, 0);
        inputs.update(dpadSource, dpadBits, false, 0, 0, false, 0, 0);
        inputs.update(leftSource, 0, leftStick.input.pointer >= 0, leftStick.input.x, leftStick.input.y, false, 0, 0);
        inputs.update(rightSource, 0, false, 0, 0, rightStick.input.pointer >= 0 && !rightStick.swipeMode(), rightStick.input.x, rightStick.input.y);
        inputs.finishFrame();
        int held = inputs.outputButtons;
        long now = SystemClock.uptimeMillis();
        for (int i = 0; i < 16; i++)
            if ((held & ~heldButtons & (1 << i)) != 0)
                pressedAt[i] = now;
        heldButtons = held;
        // a press let go too soon stays down until its time is up (unless its opposite direction is now held)
        int blockedByOpposite = 0;
        if ((held & UP) != 0)
            blockedByOpposite |= DOWN;
        if ((held & DOWN) != 0)
            blockedByOpposite |= UP;
        if ((held & LEFT) != 0)
            blockedByOpposite |= RIGHT;
        if ((held & RIGHT) != 0)
            blockedByOpposite |= LEFT;
        for (int i = 0; i < 16; i++) {
            int bit = 1 << i;
            long left = pressedAt[i] + MIN_PRESS_MS - now;
            if ((sentButtons & ~inputs.inputButtons & ~blockedByOpposite & bit) != 0 && left > 0) {
                held |= bit;
                wait = wait == 0 ? left : Math.min(wait, left);
            }
        }
        removeCallbacks(resend);
        if (wait > 0)
            postDelayed(resend, wait);
        held = InputStateAggregator.resolveOpposites(held);
        if (held == sentButtons && inputs.outputLx == sentLx && inputs.outputLy == sentLy && inputs.outputRx == sentRx && inputs.outputRy == sentRy)
            return;
        sentButtons = held;
        sentLx = inputs.outputLx; sentLy = inputs.outputLy;
        sentRx = inputs.outputRx; sentRy = inputs.outputRy;
        setState(held, sentLx, sentLy, sentRx, sentRy);
    }

    // drawing: dark translucent shapes with white outlines, lit while held; the view's alpha is the opacity
    @Override
    protected void onDraw(Canvas canvas) {
        if (!menuButtonShown())
            return;

        float u = unit;
        stroke.setStrokeWidth(2 * u);
        drawButton(canvas, menu, u);
        if (!controlsShown())
            return;

        for (int i = 0; i < buttons.size(); i++) {
            Button button = buttons.get(i);
            if (button != menu)
                drawButton(canvas, button, u);
        }
        if (latch != null)
            drawButton(canvas, latch, u);
        if (!dpadControl.hidden) {
            if (dpadControl.shape == TouchLayoutStore.SHAPE_CIRCLE)
                drawCircularDpad(canvas, u);
            else
                drawDpad(canvas);
        }
        drawStick(canvas, leftStick);
        drawStick(canvas, rightStick);
        if (editor != null)
            editor.draw(canvas, spots, leftStick, rightStick, u);
    }

    private void setFill(boolean pressed) {
        fill.setColor(pressed ? 0xa0ffffff : 0x66000000);
        stroke.setColor(pressed ? 0xffffffff : 0xccffffff);
    }

    private void drawButton(Canvas canvas, Button b, float u) {
        if (b.hidden)
            return;
        setFill(b.pressed);
        float cx = b.rect.centerX(), cy = b.rect.centerY();
        if (b.circular()) {
            float radius = b.rect.width() / 2;
            canvas.drawCircle(cx, cy, radius, fill);
            canvas.drawCircle(cx, cy, radius, stroke);
        } else {
            float corner = b.shape == TouchLayoutStore.SHAPE_SQUARE ? 0 : b.shape == TouchLayoutStore.RECTANGLE ? b.rect.height() * .15f : b.rect.height() / 2;
            canvas.drawRoundRect(b.rect, corner, corner, fill);
            canvas.drawRoundRect(b.rect, corner, corner, stroke);
        }
        int color = b.pressed && b.symbol != SYMBOL_TEXT ? 0xff202020 : b.color;
        float s = b.rect.height() * 0.24f; // a symbol's half size
        symbol.setColor(color);
        symbol.setStrokeWidth(Math.max(2 * u, b.rect.height() * 0.07f));
        switch (b.symbol) {

        case SYMBOL_TOUCH:
            canvas.drawCircle(cx, cy, s * .22f, symbol);
            canvas.drawArc(cx - s * .65f, cy - s * .65f, cx + s * .65f, cy + s * .65f, 135, 90, false, symbol);
            canvas.drawArc(cx - s * .65f, cy - s * .65f, cx + s * .65f, cy + s * .65f, -45, 90, false, symbol);
            canvas.drawArc(cx - s * 1.1f, cy - s * 1.1f, cx + s * 1.1f, cy + s * 1.1f, 135, 90, false, symbol);
            canvas.drawArc(cx - s * 1.1f, cy - s * 1.1f, cx + s * 1.1f, cy + s * 1.1f, -45, 90, false, symbol);
            break;
        case 6: case 7: case 8: case 9:
            canvas.save();
            canvas.rotate((b.symbol - 6) * 90, cx, cy);
            path.reset();
            path.moveTo(cx, cy - s);
            path.lineTo(cx + s, cy + s);
            path.lineTo(cx - s, cy + s);
            path.close();
            canvas.drawPath(path, symbol);
            canvas.restore();
            break;

        case SYMBOL_TRIANGLE:
            path.reset();
            path.moveTo(cx, cy - s * 1.05f);
            path.lineTo(cx + s * 1.1f, cy + s * 0.85f);
            path.lineTo(cx - s * 1.1f, cy + s * 0.85f);
            path.close();
            canvas.drawPath(path, symbol);
            break;
        case SYMBOL_CIRCLE:
            canvas.drawCircle(cx, cy, s, symbol);
            break;
        case SYMBOL_CROSS:
            canvas.drawLine(cx - s, cy - s, cx + s, cy + s, symbol);
            canvas.drawLine(cx - s, cy + s, cx + s, cy - s, symbol);
            break;
        case SYMBOL_SQUARE:
            canvas.drawRect(cx - s * 0.9f, cy - s * 0.9f, cx + s * 0.9f, cy + s * 0.9f, symbol);
            break;
        case SYMBOL_MENU:
            for (int i = -1; i <= 1; i++)
                canvas.drawLine(cx - s, cy + i * s * 0.75f, cx + s, cy + i * s * 0.75f, symbol);
            break;
        default:
            text.setColor(b.pressed ? 0xff202020 : Color.WHITE);

            if (b.labelWidth != b.rect.width() || b.labelHeight != b.rect.height()) {
                text.setTextSize(b.label.length() > 1 ? b.rect.height() * .42f : b.rect.height() * .55f);
                float availableWidth = b.rect.width() * .78f, measured = text.measureText(b.label);
                b.labelSize = measured > availableWidth ? text.getTextSize() * availableWidth / measured : text.getTextSize();
                b.labelWidth = b.rect.width();
                b.labelHeight = b.rect.height();
            }

            text.setTextSize(b.labelSize);
            canvas.drawText(b.label, cx, cy - (text.descent() + text.ascent()) / 2, text);
            break;
        }
    }

    private void drawDpad(Canvas canvas) {
        float cx = dpad.centerX(), cy = dpad.centerY(), half = dpad.width() / 2, arm = half / 3;
        for (int i = 0; i < 4; i++) {
            canvas.save();
            canvas.rotate(90 * i, cx, cy);
            // the up arm, turned into place: a rounded block and its arrow
            boolean pressed = (dpadBits & DPAD_BITS[i]) != 0;
            setFill(pressed);
            block.set(cx - arm, cy - half, cx + arm, cy - arm * 0.15f);
            canvas.drawRoundRect(block, arm * 0.35f, arm * 0.35f, fill);
            canvas.drawRoundRect(block, arm * 0.35f, arm * 0.35f, stroke);
            path.reset();
            float tip = cy - half + arm * 0.55f;
            path.moveTo(cx, tip);
            path.lineTo(cx + arm * 0.5f, tip + arm * 0.6f);
            path.lineTo(cx - arm * 0.5f, tip + arm * 0.6f);
            path.close();
            fill.setColor(pressed ? 0xff202020 : 0xddffffff);
            canvas.drawPath(path, fill);
            canvas.restore();
        }
    }


    private void drawCircularDpad(Canvas canvas, float u) {
        float cx = dpad.centerX(), cy = dpad.centerY(), radius = dpad.width() / 2, inner = radius * .28f;
        dpadOuter.set(cx - radius, cy - radius, cx + radius, cy + radius);
        dpadHub.set(cx - inner, cy - inner, cx + inner, cy + inner);
        setFill(false);
        canvas.drawCircle(cx, cy, radius, fill);
        stroke.setStrokeWidth(2 * u);
        canvas.drawCircle(cx, cy, radius, stroke);
        canvas.drawCircle(cx, cy, inner, stroke);
        for (int i = 0; i < DPAD_BITS.length; i++) {
            boolean pressed = (dpadBits & DPAD_BITS[i]) != 0;
            canvas.save();
            canvas.rotate(90 * i, cx, cy);
            if (pressed) {
                path.reset();
                path.arcTo(dpadOuter, 225, 90);
                path.arcTo(dpadHub, 315, -90);
                path.close();
                fill.setColor(0x99ffffff);
                canvas.drawPath(path, fill);
            }
            float diagonal = .70710678f;
            canvas.drawLine(cx + inner * diagonal, cy - inner * diagonal,
                cx + radius * diagonal, cy - radius * diagonal, stroke);
            path.reset();
            path.moveTo(cx, cy - radius * .80f);
            path.lineTo(cx + radius * .075f, cy - radius * .69f);
            path.lineTo(cx - radius * .075f, cy - radius * .69f);
            path.close();
            fill.setColor(pressed ? 0xff202020 : 0xddffffff);
            canvas.drawPath(path, fill);
            canvas.restore();
        }
    }

    private void drawStick(Canvas canvas, Stick stick) {
        if (stick.hidden)
            return;
        boolean held = stick.input.pointer >= 0;
        if (editor == null && (stick.swipeMode() || (stick.floatingMode() && !held && !stick.idle)))
            return;
        float bx = held ? stick.input.centerX : stick.homeX, by = held ? stick.input.centerY : stick.homeY;
        setFill(false);
        if (editor != null || stick.base) {
            canvas.drawCircle(bx, by, stick.radius, fill);
            canvas.drawCircle(bx, by, stick.radius, stroke);
        }
        float kx = bx + stick.input.x * stick.radius, ky = by + stick.input.y * stick.radius;
        setFill(held);
        if (editor != null || stick.knob) {
            canvas.drawCircle(kx, ky, stick.radius * .45f, fill);
            canvas.drawCircle(kx, ky, stick.radius * .45f, stroke);
        }
    }

    // Android MotionEvent pointer IDs are 0–31. Use both a separate SDL device
    // and a disjoint finger range because Vita3K tracks the finger ID on its own.
    private static final int SYNTHETIC_DEVICE = Integer.MIN_VALUE + 2;
    private static final int SYNTHETIC_FINGER_BASE = 1000;

    private final TouchLayoutPreferences preferences;
    private TouchLayoutStore savedLayout = new TouchLayoutStore();
    private TouchLayoutStore draftLayout;
    private boolean layoutReadFailed;
    private TouchLayoutEditor editor;
    private final List<LayoutControl> editableControls = new ArrayList<>();
    private int insetLeft, insetTop, insetRight, insetBottom;

    void beginEditing(TouchLayoutEditor newEditor) {
        releaseControls();
        editor = newEditor;
        draftLayout = savedLayout.copy();
        refreshEditingLayout();
    }

    void endEditing() {
        editor = null;
        draftLayout = null;
        rebuildExtraButtons();
        layoutControls();
        invalidate();
    }

    boolean saveDraft() {
        if (!preferences.save(draftLayout))
            return false;
        savedLayout = draftLayout;
        layoutReadFailed = false;
        return true;
    }

    boolean layoutReadFailed() {
        return layoutReadFailed;
    }

    void resetDraft() {
        draftLayout = new TouchLayoutStore();
        refreshEditingLayout();
    }

    TouchLayoutStore draft() {
        return draftLayout;
    }

    void refreshEditingLayout() {
        rebuildExtraButtons();
        layoutControls();
        invalidate();
    }

    private TouchLayoutStore activeLayout() {
        return draftLayout != null ? draftLayout : savedLayout;
    }

    List<LayoutControl> editableControls() {
        return editableControls;
    }

    RectF safeBounds() {
        return safeBounds;
    }

    private void rebuildEditableControls() {
        editableControls.clear();
        editableControls.addAll(buttons);
        if (latch != null)
            editableControls.add(latch);
        editableControls.add(dpadControl);
        editableControls.add(leftStick);
        editableControls.add(rightStick);
    }

    private void rebuildExtraButtons() {
        buttons.removeIf(button -> button.slot >= 0);
        for (TouchLayoutStore.Extra extra : activeLayout().extras()) {
            ControlElement element = new ControlElement(extra.id(), ControlElement.Type.BUTTON, 800, extra.mask());
            String label = extra.touch() ? "Screen touch" : ButtonAppearance.label(extra.mask());
            int symbol = extra.touch() ? SYMBOL_TOUCH : ButtonAppearance.symbol(extra.mask());
            int color = ButtonAppearance.faceColor(extra.mask());
            Button button = new Button(element, label, symbol, label, color, true);
            button.slot = extra.slot();
            button.touchButton = extra.touch();
            button.toggle = extra.toggle();
            button.targetX = extra.targetX();
            button.targetY = extra.targetY();
            button.sourceSlot = inputs.register(element);
            buttons.add(button);
        }
        rebuildEditableControls();
    }

    private void applyLayout() {
        TouchLayoutStore layout = activeLayout();
        boolean custom = !settingsMenuOpen || editor != null;
        float side = Math.min(getWidth(), getHeight());
        for (LayoutControl control : editableControls) {
            String id = control.element.id;
            control.shape = TouchLayoutStore.DEFAULT_SHAPE;
            control.hidden = custom && control != menu && layout.hidden(id);
            if (control instanceof Button button && button.slot >= 0) {
                float half = side * .07f;
                button.rect.set(getWidth() / 2f - half, getHeight() / 2f - half,
                    getWidth() / 2f + half, getHeight() / 2f + half);
                button.hidden |= !custom;
            }
            if (control instanceof Stick stick) {
                JSONObject options = custom ? layout.analog(stick == leftStick) : new JSONObject();
                stick.configure(options);
                stick.hidden |= !options.optBoolean("enabled", true);
            }
            TouchLayoutStore.Geometry geometry = custom ? layout.geometry(id) : null;
            if (geometry != null) {
                control.shape = geometry.shape();
                float x = TouchTargetMap.safe(geometry.x()) * getWidth(), y = TouchTargetMap.safe(geometry.y()) * getHeight();
                float w = Math.min(safeBounds.width(), geometry.width() * side);
                float h = Math.min(safeBounds.height(), geometry.height() * side);
                control.rect.set(x - w / 2, y - h / 2, x + w / 2, y + h / 2);
            } else if (control == rightStick && rightStick.swipeMode()) {
                control.rect.offsetTo(TouchTargetMap.pixelX(.74f, getWidth(), getHeight()) - control.rect.width() / 2,
                    TouchTargetMap.pixelY(.52f, getWidth(), getHeight()) - control.rect.height() / 2);
            }
            clampControl(control, control.rect);
            if (control instanceof Stick stick)
                stick.updateGeometry();
        }
    }

    private void clampControl(LayoutControl control, RectF rect) {
        float width = rect.width(), height = rect.height();
        float maxWidth = Math.max(1, safeBounds.width()), maxHeight = Math.max(1, safeBounds.height());
        if (control.squareGeometry || (control instanceof Button button
            && (button.circular() || control.shape == TouchLayoutStore.SHAPE_SQUARE))) {
            width = height = Math.min(width, height);
            maxWidth = maxHeight = Math.min(maxWidth, maxHeight);
        }
        float minSize = Math.min(24 * Math.min(density, unit), Math.min(maxWidth, maxHeight));
        width = clamp(width, minSize, maxWidth);
        height = clamp(height, minSize, maxHeight);
        float x = clamp(rect.centerX(), safeBounds.left + width / 2, safeBounds.right - width / 2);
        float y = clamp(rect.centerY(), safeBounds.top + height / 2, safeBounds.bottom - height / 2);
        rect.set(x - width / 2, y - height / 2, x + width / 2, y + height / 2);
    }

    void position(LayoutControl control, float x, float y, float width, float height, int shape) {
        control.shape = shape;
        scratchBounds.set(x - width / 2, y - height / 2, x + width / 2, y + height / 2);
        clampControl(control, scratchBounds);
        control.rect.set(scratchBounds);
        if (control instanceof Stick stick)
            stick.updateGeometry();
        invalidate();
    }

    void rememberPosition(LayoutControl control) {
        RectF rect = control.rect;
        float side = Math.min(getWidth(), getHeight());
        draftLayout.setGeometry(control.element.id, new TouchLayoutStore.Geometry(
            rect.centerX() / getWidth(), rect.centerY() / getHeight(),
            rect.width() / side, rect.height() / side, control.shape));
    }

    void restoreControl(LayoutControl control) {
        String id = control.element.id;
        draftLayout.setHidden(id, false);
        if (control instanceof Stick stick) {
            boolean left = stick == leftStick;
            JSONObject options = draftLayout.analog(left);
            options.remove("enabled"); // layouts from the original draft stored this separately
            draftLayout.setAnalog(left, options);
        }
        layoutControls();
        invalidate();
    }

    boolean isLeftStick(LayoutControl control) {
        return control == leftStick;
    }

    boolean swipeCameraAvailable() {
        return swipeCameraAvailable;
    }

    boolean isMenu(LayoutControl control) {
        return control == menu;
    }

    boolean isLatch(LayoutControl control) {
        return control == latch;
    }

    private long syncTouchButtons(boolean cancel) {
        long now = SystemClock.uptimeMillis(), wait = 0;
        boolean active = !cancel && editor == null && !settingsMenuOpen && controlsShown();
        for (int i = 0; i < buttons.size(); i++) {
            Button button = buttons.get(i);
            if (!button.touchButton)
                continue;
            boolean down = active && !button.hidden && button.pressed;
            if (down == button.touchSent)
                continue;
            if (down) {
                // Vita accepts coordinates up to, but excluding, the far edge.
                button.sentTouchX = TouchTargetMap.screenX(Math.min(button.targetX, 1919 / 1920f), getWidth(), getHeight());
                button.sentTouchY = TouchTargetMap.screenY(Math.min(button.targetY, 1087 / 1088f), getWidth(), getHeight());
                button.touchDownAt = now;
            } else if (active) {
                long remaining = button.touchDownAt + MIN_PRESS_MS - now;
                if (remaining > 0) {
                    wait = wait == 0 ? remaining : Math.min(wait, remaining);
                    continue;
                }
            }
            int action = down ? MotionEvent.ACTION_DOWN : cancel ? MotionEvent.ACTION_CANCEL : MotionEvent.ACTION_UP;
            SDLActivity.onNativeTouch(SYNTHETIC_DEVICE, SYNTHETIC_FINGER_BASE + button.slot, action,
                button.sentTouchX, button.sentTouchY, down ? 1 : 0);
            button.touchSent = down;
        }
        return wait;
    }

    private void rememberPointers(MotionEvent event) {
        for (int i = 0; i < event.getPointerCount(); i++)
            owners.remember(event.getPointerId(i), event.getDeviceId(),
                TouchTargetMap.normalize(event.getX(i), getWidth()), TouchTargetMap.normalize(event.getY(i), getHeight()));
    }

    private void clearPendingVirtualInput() {
        removeCallbacks(resend);
        removeCallbacks(analogFrame);
        analogScheduled = false;
        Arrays.fill(pressedAt, 0);
        heldButtons = 0;
        inputs.clear();
        if (sentButtons != 0 || sentLx != 0 || sentLy != 0 || sentRx != 0 || sentRy != 0)
            setState(0, 0, 0, 0, 0);
        sentButtons = 0;
        sentLx = sentLy = sentRx = sentRy = 0;
    }
}
