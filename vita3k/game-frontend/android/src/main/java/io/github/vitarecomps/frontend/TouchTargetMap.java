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

/** Same centered 960x544 fit used by native touch spots in OnScreenControls. */
public final class TouchTargetMap {
    public static float safe(float v) {
        return Float.isFinite(v) ? Math.max(0, Math.min(1, v)) : .5f;
    }

    static float scale(float w, float h) {
        return Math.min(Math.max(1, w) / 960f, Math.max(1, h) / 544f);
    }

    private static float pixelSpan(float size) {
        return Math.max(1, size - 1);
    }

    // Match SDLSurface: the last Android pixel maps to 1.0.
    static float normalize(float pixel, float size) {
        return pixel / pixelSpan(size);
    }

    public static float screenX(float x, float w, float h) {
        float s = scale(w, h);
        return ((w - 960 * s) / 2 + safe(x) * 960 * s) / Math.max(1, w);
    }

    public static float screenY(float y, float w, float h) {
        float s = scale(w, h);
        return ((h - 544 * s) / 2 + safe(y) * 544 * s) / Math.max(1, h);
    }

    public static float vitaX(float x, float w, float h) {
        return safe(rawVitaX(x, w, h));
    }

    public static float vitaY(float y, float w, float h) {
        return safe(rawVitaY(y, w, h));
    }

    static float pixelX(float x, float w, float h) {
        return screenX(x, w, h) * pixelSpan(w);
    }

    static float pixelY(float y, float w, float h) {
        return screenY(y, w, h) * pixelSpan(h);
    }

    static boolean inside(float x, float y, float w, float h) {
        float vx = rawVitaX(x, w, h), vy = rawVitaY(y, w, h);
        // The round trip can land a fraction of a pixel outside a fitted edge.
        float epsilon = 0.000001f;
        return vx >= -epsilon && vx <= 1 + epsilon && vy >= -epsilon && vy <= 1 + epsilon;
    }

    private static float rawVitaX(float x, float w, float h) {
        float s = scale(w, h);
        return (normalize(x, w) * w - (w - 960 * s) / 2) / (960 * s);
    }

    private static float rawVitaY(float y, float w, float h) {
        float s = scale(w, h);
        return (normalize(y, h) * h - (h - 544 * s) / 2) / (544 * s);
    }
}
