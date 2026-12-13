// SPDX-License-Identifier: GPL-2.0-or-later
package io.github.vitarecomps.frontend;

import org.json.JSONObject;

import java.io.File;
import java.util.Iterator;

final class NativeBuildRecord {
    private static final String NATIVE_PREFIX = "native-v1-";

    private NativeBuildRecord() {}

    static String stamp(JSONObject tools, String abi, long apkVersion) {
        String nativeInputs = tools.optString("native_build_sha256");
        if (nativeInputs.matches("[0-9a-f]{64}"))
            return NATIVE_PREFIX + abi + "-" + nativeInputs;
        return apkVersion + "-" + tools.optString("zip_sha256");
    }

    static boolean canReuse(File game, JSONObject record, String expected) {
        if (record.optBoolean("incomplete") || !expected.equals(record.optString("stamp")))
            return false;
        if (!expected.startsWith(NATIVE_PREFIX))
            return true;

        String title = record.optString("title");
        if (!title.matches("[A-Z]{4}[0-9]{5}")
            || !new File(game, "fs/ux0/app/" + title + "/eboot.bin").isFile())
            return false;
        JSONObject modules = record.optJSONObject("modules");
        if (modules == null || modules.length() == 0)
            return false;
        for (Iterator<String> names = modules.keys(); names.hasNext();) {
            String name = names.next();
            long size = modules.optLong(name, 0);
            if (!name.matches("ssd_aot_[A-Za-z0-9_-]+\\.so") || size <= 0)
                return false;
            File module = new File(game, name);
            if (!module.isFile() || module.length() != size)
                return false;
        }
        return true;
    }
}
