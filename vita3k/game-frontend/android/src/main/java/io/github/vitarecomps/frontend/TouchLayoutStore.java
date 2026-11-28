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
import org.json.JSONException;
import org.json.JSONObject;
import org.json.JSONTokener;

import java.util.ArrayList;
import java.util.List;

/** Versioned, Android-independent model for the touch-layout preference. */
final class TouchLayoutStore {
    static final int MAX_EXTRAS = 24;
    static final int DEFAULT_SHAPE = 0, SHAPE_CIRCLE = 1, SHAPE_SQUARE = 2, RECTANGLE = 3;
    private static final int VERSION = 1;
    private static final String VERSION_KEY = "version";
    private static final String EXTRAS = "extra_buttons";
    private static final String HIDDEN = "hidden_buttons";
    private static final String ANALOG = "analog_settings";

    enum Status { MISSING, LOADED, INVALID }

    record LoadResult(Status status, TouchLayoutStore layout, Exception error) {}
    record Geometry(float x, float y, float width, float height, int shape) {}
    record Extra(int slot, int mask, boolean toggle, boolean touch, float targetX, float targetY) {
        String id() {
            return "custom_" + slot;
        }
    }

    private final JSONObject data;

    TouchLayoutStore() {
        this(new JSONObject());
    }

    private TouchLayoutStore(JSONObject data) {
        this.data = data;
    }

    static LoadResult load(String saved) {
        if (saved == null)
            return new LoadResult(Status.MISSING, new TouchLayoutStore(), null);
        try {
            JSONTokener parser = new JSONTokener(saved);
            Object root = parser.nextValue();
            if (!(root instanceof JSONObject object) || parser.nextClean() != 0)
                throw new JSONException("Expected a touch layout object");
            if (object.has(VERSION_KEY) && object.getInt(VERSION_KEY) != VERSION)
                throw new JSONException("Unsupported touch layout version");
            TouchLayoutStore layout = new TouchLayoutStore(object);
            layout.validate();
            return new LoadResult(Status.LOADED, layout, null);
        } catch (JSONException e) {
            return invalid(e);
        }
    }

    static LoadResult invalid(Exception error) {
        return new LoadResult(Status.INVALID, null, error);
    }

    private void validate() throws JSONException {
        if (data.has(HIDDEN)) {
            JSONObject hidden = data.getJSONObject(HIDDEN);
            for (var keys = hidden.keys(); keys.hasNext(); )
                hidden.getBoolean(keys.next());
        }
        if (data.has(ANALOG)) {
            JSONObject analog = data.getJSONObject(ANALOG);
            for (var keys = analog.keys(); keys.hasNext(); )
                analog.getJSONObject(keys.next());
        }
        if (data.has(EXTRAS)) {
            JSONArray extras = data.getJSONArray(EXTRAS);
            if (extras.length() > MAX_EXTRAS)
                throw new JSONException("Too many extra buttons");
            boolean[] used = new boolean[MAX_EXTRAS];
            for (int i = 0; i < extras.length(); i++) {
                JSONObject item = extras.getJSONObject(i);
                int slot = item.getInt("slot");
                if (slot < 0 || slot >= MAX_EXTRAS || used[slot])
                    throw new JSONException("Invalid extra button slot");
                used[slot] = true;
                if (!item.optBoolean("touch", false) && !validMask(item.getInt("bit")))
                    throw new JSONException("Invalid extra button mask");
            }
        }
        for (var keys = data.keys(); keys.hasNext(); ) {
            String key = keys.next();
            if (key.equals(VERSION_KEY) || key.equals(ANALOG) || key.equals(EXTRAS) || key.equals(HIDDEN))
                continue;
            JSONObject geometry = data.getJSONObject(key);
            if (!finite(geometry.getDouble("x")) || !finite(geometry.getDouble("y"))
                || !finite(geometry.getDouble("w")) || !finite(geometry.getDouble("h"))
                || geometry.getDouble("w") <= 0 || geometry.getDouble("h") <= 0)
                throw new JSONException("Invalid geometry for " + key);
        }
    }

    private static boolean finite(double value) {
        return Float.isFinite((float) value);
    }

    String serialize() {
        put(data, VERSION_KEY, VERSION);
        return data.toString();
    }

    TouchLayoutStore copy() {
        return new TouchLayoutStore(copyObject(data));
    }

    Geometry geometry(String id) {
        JSONObject value = data.optJSONObject(id);
        if (value == null)
            return null;
        int shape = Math.max(DEFAULT_SHAPE, Math.min(RECTANGLE, value.optInt("shape", DEFAULT_SHAPE)));
        return new Geometry((float) value.optDouble("x"), (float) value.optDouble("y"),
            (float) value.optDouble("w"), (float) value.optDouble("h"), shape);
    }

    void setGeometry(String id, Geometry geometry) {
        JSONObject value = new JSONObject();
        put(value, "x", geometry.x());
        put(value, "y", geometry.y());
        put(value, "w", geometry.width());
        put(value, "h", geometry.height());
        put(value, "shape", geometry.shape());
        put(data, id, value);
    }

    boolean hidden(String id) {
        JSONObject hidden = data.optJSONObject(HIDDEN);
        return hidden != null && hidden.optBoolean(id, false);
    }

    void setHidden(String id, boolean hidden) {
        if (hidden)
            put(section(HIDDEN), id, true);
        else if (data.has(HIDDEN))
            data.optJSONObject(HIDDEN).remove(id);
    }

    JSONObject analog(boolean left) {
        JSONObject analog = data.optJSONObject(ANALOG);
        JSONObject value = analog != null ? analog.optJSONObject(left ? "left" : "right") : null;
        return value != null ? copyObject(value) : new JSONObject();
    }

    void setAnalog(boolean left, JSONObject value) {
        put(section(ANALOG), left ? "left" : "right", copyObject(value));
    }

    List<Extra> extras() {
        JSONArray values = data.optJSONArray(EXTRAS);
        List<Extra> extras = new ArrayList<>();
        if (values == null)
            return extras;
        for (int i = 0; i < values.length(); i++) {
            JSONObject item = values.optJSONObject(i);
            boolean touch = item.optBoolean("touch", false);
            extras.add(new Extra(item.optInt("slot"), touch ? 0 : item.optInt("bit"),
                !touch && item.optBoolean("toggle", false), touch,
                TouchTargetMap.safe((float) item.optDouble("targetX", .5)),
                TouchTargetMap.safe((float) item.optDouble("targetY", .5))));
        }
        return extras;
    }

    Extra addExtra(int mask, boolean toggle, boolean touch, float x, float y) {
        if (!touch && !validMask(mask))
            throw new IllegalArgumentException("Invalid button combination");
        boolean[] used = new boolean[MAX_EXTRAS];
        for (Extra extra : extras())
            used[extra.slot()] = true;
        for (int slot = 0; slot < used.length; slot++) {
            if (used[slot])
                continue;
            JSONArray values = data.optJSONArray(EXTRAS);
            if (values == null) {
                values = new JSONArray();
                put(data, EXTRAS, values);
            }
            JSONObject item = new JSONObject();
            put(item, "slot", slot);
            put(item, "bit", mask);
            put(item, "toggle", toggle);
            put(item, "touch", touch);
            put(item, "targetX", TouchTargetMap.safe(x));
            put(item, "targetY", TouchTargetMap.safe(y));
            values.put(item);
            return new Extra(slot, mask, toggle, touch, TouchTargetMap.safe(x), TouchTargetMap.safe(y));
        }
        return null;
    }

    void removeExtra(int slot) {
        JSONArray values = data.optJSONArray(EXTRAS);
        int i = indexOfExtra(values, slot);
        if (i >= 0) {
            values.remove(i);
            data.remove("custom_" + slot);
        }
    }

    void setTarget(int slot, float x, float y) {
        JSONArray values = data.optJSONArray(EXTRAS);
        int i = indexOfExtra(values, slot);
        if (i >= 0) {
            JSONObject item = values.optJSONObject(i);
            put(item, "targetX", TouchTargetMap.safe(x));
            put(item, "targetY", TouchTargetMap.safe(y));
        }
    }

    static boolean validMask(int mask) {
        return mask != 0 && (mask & ~0xfcf9) == 0 && InputStateAggregator.resolveOpposites(mask) == mask;
    }

    private static int indexOfExtra(JSONArray values, int slot) {
        if (values != null)
            for (int i = 0; i < values.length(); i++)
                if (values.optJSONObject(i).optInt("slot", -1) == slot)
                    return i;
        return -1;
    }

    private JSONObject section(String key) {
        JSONObject value = data.optJSONObject(key);
        if (value == null) {
            value = new JSONObject();
            put(data, key, value);
        }
        return value;
    }

    static JSONObject copyObject(JSONObject object) {
        try {
            return new JSONObject(object.toString());
        } catch (JSONException e) {
            throw new IllegalStateException(e);
        }
    }

    static void put(JSONObject object, String key, Object value) {
        try {
            object.put(key, value);
        } catch (JSONException e) {
            throw new IllegalArgumentException(e);
        }
    }
}
