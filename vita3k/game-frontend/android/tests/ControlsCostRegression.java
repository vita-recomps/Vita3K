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

import java.util.HashMap;

public class ControlsCostRegression {
    static class SystemClock {
        static long time;

        static long uptimeMillis() {
            return time;
        }
    }

    static class Settings extends HashMap<String, Object> {
        int optInt(String k, int d) {
            Object v = get(k);
            return v instanceof Number ? ((Number) v).intValue() : d;
        }

        double optDouble(String k, double d) {
            Object v = get(k);
            return v instanceof Number ? ((Number) v).doubleValue() : d;
        }

        boolean optBoolean(String k, boolean d) {
            Object v = get(k);
            return v instanceof Boolean ? (Boolean) v : d;
        }
    }

    float density = 2;
    int schedules;

    int getWidth() {
        return 2000;
    }

    int getHeight() {
        return 1000;
    }

    void scheduleAnalog() {
        schedules++;
    }

    static void same(float a, float b) {
        if (Math.abs(a - b) > .00001f || Float.isNaN(a) != Float.isNaN(b))
            throw new AssertionError(a + " != " + b);
    }

    final class OldStick {
        Settings config = new Settings();
        final FloatingAnalog floating = new FloatingAnalog();

        boolean available() {
            return config.optBoolean("enabled", true);
        }

        int mode() {
            return config.optInt("mode", 0);
        }

        float option(String k, float fallback) {
            return (float) config.optDouble(k, fallback);
        }

        boolean region(float x, float y) {
            return AnalogActivation.contains(
                    x,
                    y,
                    homeX,
                    homeY,
                    radius,
                    option("margin", 24),
                    density,
                    option("activationScale", 1.5f));
        }

        boolean tick() {
            if (pointer < 0 || mode() == 0) return false;
            boolean pending = floating.tick(SystemClock.uptimeMillis(), option("smoothing", 0));
            x = floating.x;
            y = floating.y;
            centerX = floating.baseX;
            centerY = floating.baseY;
            return pending;
        }

        private final AnalogControl analog = new AnalogControl();
        float homeX, homeY, radius; // where it rests, the base's radius
        float centerX, centerY; // while held: where the finger came down
        float x, y; // -1 to 1, right and down positive
        int pointer = -1;

        void press(int id, float px, float py) {
            pointer = id;
            centerX = px;
            centerY = py;
            x = y = 0;
            if (mode() != 0) {
                floating.press(
                        mode() == 1 ? homeX : px,
                        mode() == 1 ? homeY : py,
                        SystemClock.uptimeMillis());
                move(px, py);
            }
        }

        void move(float px, float py) {
            if (mode() != 0) {
                floating.move(
                        px,
                        py,
                        Math.max(20, Math.min(160, option("radius", 60))) * density,
                        mode() == 2 && config.optBoolean("follow", false),
                        option("sx", 1),
                        option("sy", 1),
                        option("dead", .08f),
                        option("maximum", 1),
                        config.optInt("curve", 0),
                        config.optInt("restrict", 0),
                        config.optBoolean("invertX", false),
                        config.optBoolean("invertY", false));
                tick();
                scheduleAnalog();
                return;
            }
            analog.move(px - centerX, py - centerY, radius);
            x = analog.x;
            y = analog.y;
        }

        void release() {
            analog.release();
            floating.release();
            pointer = -1;
            x = y = 0;
        }
    }

    public static void main(String[] args) {
        ControlsCostRegression h = new ControlsCostRegression();
        int samples = 0, oldUnsmoothed = 0, newUnsmoothed = 0;
        for (int mode = 0; mode <= 2; mode++)
            for (int smooth = 0; smooth < 3; smooth++)
                for (int restrict = 0; restrict < 5; restrict++) {
                    OldStick old = h.new OldStick();
                    StickInput opt = new StickInput();
                    Settings settings = new Settings();
                    settings.put("mode", mode);
                    settings.put("smoothing", smooth * .3);
                    settings.put("restrict", restrict);
                    settings.put("follow", true);
                    settings.put("sx", 1.4);
                    settings.put("sy", .8);
                    settings.put("invertY", true);
                    settings.put("curve", restrict % 3);
                    old.config = settings;
                    opt.response = new StickInput.Response(mode, 60 * h.density, 1.4f, .8f,
                        .08f, 1, (float) (smooth * .3), restrict % 3, restrict, true, false, true);
                    old.radius = 60;
                    old.homeX = 120;
                    old.homeY = 150;
                    SystemClock.time = 0;
                    old.press(7, 100, 100);
                    opt.press(7, 100, 100, old.homeX, old.homeY, old.radius, SystemClock.time);
                    for (int i = 1; i <= 500; i++) {
                        SystemClock.time = i * 16;
                        float x = 100 + (float) Math.sin(i * .07) * 180,
                                y = 100 + (float) Math.cos(i * .09) * 160;
                        h.schedules = 0;
                        old.move(x, y);
                        int before = h.schedules;
                        int after = opt.move(x, y, old.radius, SystemClock.time) ? 1 : 0;
                        if (smooth == 0) {
                            oldUnsmoothed += before;
                            newUnsmoothed += after;
                        }
                        same(old.x, opt.x);
                        same(old.y, opt.y);
                        same(old.centerX, opt.centerX);
                        same(old.centerY, opt.centerY);
                        samples++;
                    }
                    old.release();
                    opt.release();
                    same(old.x, opt.x);
                    same(old.y, opt.y);
                    if (opt.pointer != -1 || opt.tick(SystemClock.time + 16))
                        throw new AssertionError("Released stick must not schedule an update");
                }
        if (newUnsmoothed != 0 || oldUnsmoothed == 0)
            throw new AssertionError("redundant scheduling");
        System.out.println(
                "PASS "
                        + samples
                        + " stick samples: identical"
                        + " axes/base/release; unsmoothed schedule requests "
                        + oldUnsmoothed
                        + " -> "
                        + newUnsmoothed
                        + " in test sequence");
    }
}
