// SPDX-License-Identifier: GPL-2.0-or-later
package io.github.vitarecomps.frontend;

import org.json.JSONObject;

import java.nio.file.Files;
import java.nio.file.Path;

final class NativeBuildRecordTest {
    public static void main(String[] args) throws Exception {
        JSONObject tools = new JSONObject()
            .put("native_build_sha256", "a".repeat(64))
            .put("zip_sha256", "archive-1");
        String oldApk = NativeBuildRecord.stamp(tools, "2", 7);
        tools.put("zip_sha256", "archive-2");
        check(oldApk.equals(NativeBuildRecord.stamp(tools, "2", 8)), "reuse after APK and ZIP metadata change");
        check(!oldApk.equals(NativeBuildRecord.stamp(tools, "3", 8)), "ABI bump invalidates native build");
        tools.put("native_build_sha256", "b".repeat(64));
        check(!oldApk.equals(NativeBuildRecord.stamp(tools, "2", 8)), "native input change invalidates native build");
        tools.remove("native_build_sha256");
        check("8-archive-2".equals(NativeBuildRecord.stamp(tools, "2", 8)), "older bundles keep versioned stamps");

        Path game = Files.createTempDirectory("android-build-record");
        Path title = Files.createDirectories(game.resolve("fs/ux0/app/PCSA00152")).resolve("eboot.bin");
        Path module = game.resolve("ssd_aot_eboot.so");
        try {
            Files.write(title, new byte[] {1});
            Files.write(module, new byte[] {1, 2, 3});
            JSONObject record = new JSONObject().put("stamp", oldApk).put("title", "PCSA00152")
                .put("modules", new JSONObject().put(module.getFileName().toString(), 3));
            check(NativeBuildRecord.canReuse(game.toFile(), record, oldApk), "reuse complete compatible install");
            record.put("incomplete", true);
            check(!NativeBuildRecord.canReuse(game.toFile(), record, oldApk), "interrupted install rebuilds");
            record.remove("incomplete");
            Files.write(module, new byte[] {1});
            check(!NativeBuildRecord.canReuse(game.toFile(), record, oldApk), "truncated module rebuilds");
            Files.delete(module);
            check(!NativeBuildRecord.canReuse(game.toFile(), record, oldApk), "missing module rebuilds");
            Files.write(module, new byte[] {1, 2, 3});
            Files.delete(title);
            check(!NativeBuildRecord.canReuse(game.toFile(), record, oldApk), "missing build title rebuilds");
        } finally {
            Files.deleteIfExists(module);
            Files.deleteIfExists(title);
            for (Path dir = title.getParent(); !dir.equals(game); dir = dir.getParent())
                Files.delete(dir);
            Files.delete(game);
        }
        System.out.println("PASS Android native build record compatibility and integrity");
    }

    private static void check(boolean outcome, String description) {
        if (!outcome)
            throw new AssertionError(description);
    }
}
