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

/** The stick response and animation decisions, independent of Android events and time. */
final class StickInput {
    static final int CLASSIC = 0, FIXED = 1, FLOATING = 2, SWIPE = 3;

    record Response(int mode, float travelRadius, float sensitivityX, float sensitivityY,
        float deadzone, float maximum, float smoothing, int curve, int restriction,
        boolean follow, boolean invertX, boolean invertY) {}

    private final AnalogControl classic = new AnalogControl();
    private final FloatingAnalog floating = new FloatingAnalog();
    Response response = new Response(CLASSIC, 60, 1, 1, .08f, 1, 0, 0, 0, false, false, false);
    float centerX, centerY, x, y;
    float swipeDx, swipeDy;
    private boolean swiping;
    int pointer = -1;

    boolean press(int id, float px, float py, float homeX, float homeY, float baseRadius, long now) {
        pointer = id;
        centerX = px;
        centerY = py;
        x = y = 0;
        if (response.mode == CLASSIC || response.mode == SWIPE)
            return false;
        floating.press(response.mode == FIXED ? homeX : px, response.mode == FIXED ? homeY : py, now);
        return move(px, py, baseRadius, now);
    }

    boolean swipe(float px, float py, float slop) {
        float dx = px - centerX, dy = py - centerY;
        if (pointer < 0 || (dx == 0 && dy == 0) || (!swiping && dx * dx + dy * dy < slop * slop))
            return false;
        swiping = true;
        centerX = px;
        centerY = py;
        swipeDx = dx * response.sensitivityX * (response.invertX ? -1 : 1);
        swipeDy = dy * response.sensitivityY * (response.invertY ? -1 : 1);
        return true;
    }

    boolean move(float px, float py, float baseRadius, long now) {
        if (response.mode == CLASSIC) {
            classic.move(px - centerX, py - centerY, baseRadius);
            x = classic.x;
            y = classic.y;
            return false;
        }
        floating.move(px, py, response.travelRadius, response.mode == FLOATING && response.follow,
            response.sensitivityX, response.sensitivityY, response.deadzone, response.maximum,
            response.curve, response.restriction, response.invertX, response.invertY);
        return tick(now);
    }

    boolean tick(long now) {
        if (pointer < 0 || response.mode == CLASSIC || response.mode == SWIPE)
            return false;
        boolean pending = floating.tick(now, response.smoothing);
        x = floating.x;
        y = floating.y;
        centerX = floating.baseX;
        centerY = floating.baseY;
        return pending;
    }

    void release() {
        classic.release();
        floating.release();
        pointer = -1;
        x = y = 0;
        swiping = false;
        swipeDx = swipeDy = 0;
    }
}
