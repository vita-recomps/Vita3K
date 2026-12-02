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

import org.json.JSONArray;
import org.json.JSONObject;

final class TouchLayoutTest {
    private static final int UP = 0x10, RIGHT = 0x20, DOWN = 0x40, LEFT = 0x80;
    private static final int L = 0x400, R = 0x800, CROSS = 0x4000;

    public static void main(String[] args) {
        touchTargets();
        activation();
        swipeCamera();
        sources();
        pointers();
        toolPlacement();
        storage();
        System.out.println("PASS touch targets, analog activation, swipe camera, input sources, pointers, editor geometry and layout storage");
    }

    private static void touchTargets() {
        for (int[] screen : new int[][] { { 1920, 1080 }, { 2400, 1080 }, { 1600, 1200 } }) {
            int width = screen[0], height = screen[1];
            for (float x : new float[] { 0, .03f, .231f, .5f, .963f, 1 })
                for (float y : new float[] { 0, .048f, .476f, .5f, .971f, 1 }) {
                    float px = TouchTargetMap.pixelX(x, width, height);
                    float py = TouchTargetMap.pixelY(y, width, height);
                    check(TouchTargetMap.inside(px, py, width, height), "target within rendered frame");
                    near(TouchTargetMap.vitaX(px, width, height), x);
                    near(TouchTargetMap.vitaY(py, width, height), y);
                    near(TouchTargetMap.normalize(px, width), TouchTargetMap.screenX(x, width, height));
                    near(TouchTargetMap.normalize(py, height), TouchTargetMap.screenY(y, width, height));
                }
            int pickX = width / 2 + 123, pickY = height / 2 - 167;
            near(TouchTargetMap.normalize(pickX, width),
                TouchTargetMap.screenX(TouchTargetMap.vitaX(pickX, width, height), width, height));
            near(TouchTargetMap.normalize(pickY, height),
                TouchTargetMap.screenY(TouchTargetMap.vitaY(pickY, width, height), width, height));
            near(TouchTargetMap.vitaX(-100, width, height), 0);
            near(TouchTargetMap.vitaY(height + 100, width, height), 1);
            near(TouchTargetMap.vitaX(Float.NaN, width, height), .5f);
            check(!TouchTargetMap.inside(-100, -100, width, height), "ignore touches outside the picture");
        }
    }

    private static void activation() {
        near(AnalogActivation.reach(60, 100, 2, 20), 660);
        near(AnalogActivation.reach(60, -24, 2, -2), 60);
        near(AnalogActivation.reach(60, 20, 2, Float.NaN), 150);
        near(AnalogActivation.reach(-1, 20, 2, 1), 0);
        near(AnalogActivation.reach(1, Float.NaN, 2, 1), 0);
        check(AnalogActivation.contains(250, 200, 100, 200, 60, 20, 2, 1.5f), "edge of anchored area");
        check(!AnalogActivation.contains(251, 200, 100, 200, 60, 20, 2, 1.5f), "outside anchored area");
        check(!AnalogActivation.contains(Float.NaN, 200, 100, 200, 60, 20, 2, 1.5f), "invalid finger");
        check(!AnalogActivation.contains(100, 200, Float.POSITIVE_INFINITY, 200, 60, 20, 2, 1.5f), "invalid anchor");
        check(!AnalogActivation.contains(100, 200, 100, 200, -1, 20, 2, 1.5f), "invalid radius");
    }

    private static void swipeCamera() {
        StickInput stick = new StickInput();
        stick.response = new StickInput.Response(StickInput.SWIPE, 60, 2, .5f, .08f, 1, 0, 0, 0, false, false, true);
        check(!stick.swipe(20, 20, 8), "requires an owned pointer");
        check(!stick.press(7, 100, 100, 40, 40, 60, 0), "swipe press does not schedule analog motion");
        check(!stick.swipe(105, 103, 8), "ignore jitter before dragging");
        check(stick.swipe(111, 106, 8), "start after touch slop");
        near(stick.swipeDx, 22);
        near(stick.swipeDy, -3);
        check(stick.swipe(108, 108, 8), "track small relative moves once dragging");
        near(stick.swipeDx, -6);
        near(stick.swipeDy, -1);
        check(!stick.swipe(108, 108, 8), "a stationary finger does not turn");
        check(!stick.tick(17), "swipe does not tick the stick");
        near(stick.x, 0);
        near(stick.y, 0);
        stick.release();
        near(stick.swipeDx, 0);
        near(stick.swipeDy, 0);
        stick.press(9, 300, 240, 40, 40, 60, 40);
        check(!stick.swipe(301, 241, 8), "fresh pointer starts with fresh slop and origin");
    }

    private static ControlElement source(String id, int mask) {
        return new ControlElement(id, ControlElement.Type.BUTTON, 800, mask);
    }

    private static void sources() {
        InputStateAggregator input = new InputStateAggregator(3);
        int a = input.register(source("a", L | R | UP | RIGHT));
        int b = input.register(source("b", DOWN | LEFT | R | CROSS));
        int c = input.register(source("c", 0));
        input.beginFrame();
        input.update(a, L | R | UP | RIGHT, true, .25f, .5f, false, 0, 0);
        input.update(b, DOWN | LEFT | R | CROSS, true, -.25f, -.5f, false, 0, 0);
        input.update(c, 0, false, 0, 0, true, 2, Float.NaN);
        input.finishFrame();
        check(input.outputButtons == (L | R | CROSS), "combine masks and cancel opposite directions");
        near(input.outputLx, -.25f);
        near(input.outputLy, -.5f);
        near(input.outputRx, 1);
        near(input.outputRy, 0);
        input.beginFrame();
        input.update(a, L | R | UP | RIGHT, true, .25f, .5f, false, 0, 0);
        input.finishFrame();
        check(input.outputButtons == (L | R | UP | RIGHT), "releasing a source preserves shared buttons");
        near(input.outputLx, .25f);
        near(input.outputRx, 0);
        for (int i = 0; i < 100; i++)
            check(input.register(source("b", i)) == b && input.sourceCount() == 3, "stable source slot");
        input.clear();
        check(input.outputButtons == 0, "clear all buttons");
        near(input.outputLx, 0);
        near(input.outputLy, 0);
    }

    private static void pointers() {
        TouchInputManager input = new TouchInputManager(3);
        input.put(8, 1);
        input.put(5, 2);
        input.put(11, 3);
        input.remember(5, 56, .35f, .9f);
        input.remember(11, -1, .4f, .21f);
        input.delete(8);
        check(input.size() == 2 && input.keyAt(0) == 5 && input.keyAt(1) == 11, "delete shifts pointers in order");
        check(input.valueAt(0) == 2 && input.deviceAt(0) == 56 && input.deviceAt(1) == -1, "cancel carries owner and device");
        near(input.xAt(0), .35f);
        near(input.yAt(0), .9f);
        near(input.xAt(1), .4f);
        near(input.yAt(1), .21f);
        input.setValueAt(0, 0);
        check(input.get(5, -1) == 0 && input.get(8, -1) == -1, "owner lookup");
        input.clear();
        input.put(0, 1);
        check(input.size() == 1 && input.deviceAt(0) == 0, "new pointer has no stale state");
    }

    private static void toolPlacement() {
        for (int[] screen : new int[][] { { 1920, 1080 }, { 300, 180 }, { 38, 24 }, { 3, 2 } }) {
            float w = screen[0], h = screen[1];
            for (float x : new float[] { 0, w * .8f, w * .4f })
                for (float y : new float[] { 0, h * .8f, h * .4f }) {
                    float[] tools = EditorGeometry.tools(x, y, x + w * .2f, y + h * .2f, w, h, 3);
                    float radius = tools[6];
                    for (int i = 0; i < 3; i++) {
                        float tx = tools[2 * i], ty = tools[2 * i + 1];
                        check(tx >= radius && ty >= radius && tx <= w - radius && ty <= h - radius, "tools fit in viewport");
                        for (int j = 0; j < i; j++)
                            check(Math.hypot(tx - tools[2 * j], ty - tools[2 * j + 1]) >= 2 * radius, "tools do not overlap");
                    }
                }
        }
    }

    private static void storage() {
        var fresh = TouchLayoutStore.load(null);
        check(fresh.status() == TouchLayoutStore.Status.MISSING, "distinguish missing from malformed");
        TouchLayoutStore layout = fresh.layout();
        var geometry = new TouchLayoutStore.Geometry(.31f, .82f, .14f, .07f, TouchLayoutStore.RECTANGLE);
        layout.setGeometry("button_8", geometry);
        layout.setHidden("dpad", true);
        layout.setHidden("left_stick", true);
        layout.setAnalog(false, new JSONObject()
            .put("mode", 2).put("activationScale", 2.75).put("margin", 10).put("radius", 90)
            .put("sx", 1.4).put("sy", .85).put("dead", .15).put("maximum", .8)
            .put("smoothing", .55).put("curve", 1).put("restrict", 2)
            .put("follow", true).put("invertX", false).put("invertY", true)
            .put("base", false).put("knob", true).put("idle", true).put("visibilityVersion", 1));
        var combo = layout.addExtra(L | R, true, false, .5f, .5f);
        var touch = layout.addExtra(0, false, true, .2f, .8f);
        layout.setTarget(touch.slot(), .17f, .71f);
        layout.setGeometry(touch.id(), geometry);
        String saved = layout.serialize();
        var result = TouchLayoutStore.load(saved);
        check(result.status() == TouchLayoutStore.Status.LOADED, "read saved layout");
        var loaded = result.layout();
        check(geometry.equals(loaded.geometry("button_8")) && geometry.equals(loaded.geometry(touch.id())), "geometry and shape round trip");
        check(loaded.hidden("dpad") && loaded.hidden("left_stick") && !loaded.hidden("menu"), "hidden controls round trip");
        check(loaded.extras().get(0).equals(combo), "combo and toggle round trip");
        var loadedTouch = loaded.extras().get(1);
        check(loadedTouch.touch() && loadedTouch.slot() == touch.slot(), "touch button identity");
        near(loadedTouch.targetX(), .17f);
        near(loadedTouch.targetY(), .71f);
        check(layout.analog(false).similar(loaded.analog(false)), "all analog options round trip");
        check(!TouchLayoutStore.validMask(UP | DOWN) && !TouchLayoutStore.validMask(RIGHT | LEFT), "reject opposite directions");

        var draft = loaded.copy();
        draft.setHidden("dpad", false);
        draft.removeExtra(touch.slot());
        check(draft.geometry(touch.id()) == null && draft.extras().size() == 1 && loaded.hidden("dpad")
            && loaded.geometry(touch.id()) != null, "discard leaves committed controls intact");
        check(draft.addExtra(CROSS, false, false, .5f, .5f).slot() == touch.slot(), "deleted slot is reused");
        for (int i = 2; i < TouchLayoutStore.MAX_EXTRAS; i++)
            check(draft.addExtra(CROSS, false, false, .5f, .5f) != null, "can use all available slots");
        check(draft.addExtra(CROSS, false, false, .5f, .5f) == null, "enforce capacity");
        var overflow = new JSONObject(draft.serialize());
        JSONArray extraRecords = overflow.getJSONArray("extra_buttons");
        extraRecords.put(new JSONObject().put("slot", 24).put("bit", L));
        for (String broken : new String[] { "{", "[]", "{} trailing", "{\"version\":99}",
            "{\"hidden_buttons\":[]}", "{\"left_stick\":{\"x\":0.5}}",
            "{\"extra_buttons\":[{\"slot\":0,\"bit\":80}]}", overflow.toString() }) {
            var failed = TouchLayoutStore.load(broken);
            check(failed.status() == TouchLayoutStore.Status.INVALID && failed.layout() == null && failed.error() != null,
                "invalid input has no replacement layout");
        }
        var legacy = TouchLayoutStore.load("{\"analog_settings\":{\"left\":{\"mode\":2,\"enabled\":false}}}");
        check(legacy.status() == TouchLayoutStore.Status.LOADED && !legacy.layout().analog(true).getBoolean("enabled"), "read unversioned layouts");
        check(loaded.hidden("dpad") && loaded.extras().size() == 2, "failed reads leave valid state alone");
    }

    private static void near(float actual, float expected) {
        check(Float.isFinite(actual) && Math.abs(actual - expected) < .00001f, actual + " != " + expected);
    }

    private static void check(boolean condition, String message) {
        if (!condition)
            throw new AssertionError(message);
    }
}
