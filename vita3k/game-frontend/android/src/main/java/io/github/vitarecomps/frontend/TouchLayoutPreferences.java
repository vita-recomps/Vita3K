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
import android.content.SharedPreferences;
import android.util.Log;

/** Stores one layout per Android app. Only the editor's Save action writes the preference. */
final class TouchLayoutPreferences {
    private static final String TAG = "TouchLayoutPreferences";
    private static final String KEY = "layout";
    private final SharedPreferences preferences;

    TouchLayoutPreferences(Context context) {
        preferences = context.getSharedPreferences("touch-layout", Context.MODE_PRIVATE);
    }

    TouchLayoutStore.LoadResult load() {
        TouchLayoutStore.LoadResult result;
        try {
            result = TouchLayoutStore.load(preferences.getString(KEY, null));
        } catch (RuntimeException e) {
            result = TouchLayoutStore.invalid(e);
        }
        if (result.status() == TouchLayoutStore.Status.INVALID)
            Log.w(TAG, "Could not read saved touch layout", result.error());
        return result;
    }

    boolean save(TouchLayoutStore layout) {
        try {
            if (preferences.edit().putString(KEY, layout.serialize()).commit())
                return true;
            Log.w(TAG, "Could not commit touch layout");
        } catch (RuntimeException e) {
            Log.w(TAG, "Could not save touch layout", e);
        }
        return false;
    }
}
