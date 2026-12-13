package io.github.vitarecomps.frontend;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

public class DriverPackageTest {
    private static void check(boolean value, String message) {
        if (!value)
            throw new AssertionError(message);
    }

    private static byte[] elf(int eiClass, int eiData, int eType, int eMachine, int extraBytes) {
        byte[] b = new byte[20 + extraBytes];
        b[0] = 0x7f;
        b[1] = 'E';
        b[2] = 'L';
        b[3] = 'F';
        b[4] = (byte) eiClass;
        b[5] = (byte) eiData;
        b[16] = (byte) (eType & 0xff);
        b[17] = (byte) ((eType >> 8) & 0xff);
        b[18] = (byte) (eMachine & 0xff);
        b[19] = (byte) ((eMachine >> 8) & 0xff);
        return b;
    }

    private static byte[] arm64So(int extraBytes) {
        return elf(2, 1, 3, 183, extraBytes);
    }

    private static byte[] makeZip(Map<String, byte[]> entries) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        try (ZipOutputStream zip = new ZipOutputStream(out)) {
            for (Map.Entry<String, byte[]> e : entries.entrySet()) {
                zip.putNextEntry(new ZipEntry(e.getKey()));
                if (e.getValue() != null)
                    zip.write(e.getValue());
                zip.closeEntry();
            }
        }
        return out.toByteArray();
    }

    private static void expectReject(
            byte[] zipBytes,
            String displayName,
            File cacheDir,
            File driversDir,
            long maxZip,
            long maxExpanded,
            int maxEntries,
            String label) {
        try {
            DriverPackage.install(
                    new ByteArrayInputStream(zipBytes),
                    displayName,
                    cacheDir,
                    driversDir,
                    maxZip,
                    maxExpanded,
                    maxEntries);
            throw new AssertionError("Expected rejection for: " + label);
        } catch (IOException expected) {
        }
    }

    public static void main(String[] args) throws Exception {
        // Path safety checks
        for (String ok : new String[] {"vulkan.adreno.so", "meta.json", "lib/vulkan.so", "sub/"})
            check(DriverPackage.isSafeEntryPath(ok), "Should allow safe path: " + ok);
        for (String bad :
                new String[] {
                    null,
                    "",
                    "/",
                    "/abs.so",
                    "../evil.so",
                    "a/../evil.so",
                    "./vulkan.so",
                    "a/./vulkan.so",
                    "a//b.so",
                    "a\\b.so",
                    "C:vulkan.so",
                    "bad\0name.so",
                    "bad\nname.so",
                    "x".repeat(241)
                })
            check(!DriverPackage.isSafeEntryPath(bad), "Should reject unsafe path: " + bad);

        // ELF checks
        check(DriverPackage.isArm64SharedLibrary(arm64So(0), 20), "Valid ARM64 ET_DYN");
        check(!DriverPackage.isArm64SharedLibrary(arm64So(0), 19), "Truncated header");
        check(!DriverPackage.isArm64SharedLibrary(elf(1, 1, 3, 183, 0), 20), "32-bit ELF");
        check(!DriverPackage.isArm64SharedLibrary(elf(2, 2, 3, 183, 0), 20), "Big-endian ELF");
        check(!DriverPackage.isArm64SharedLibrary(elf(2, 1, 2, 183, 0), 20), "ET_EXEC not ET_DYN");
        check(!DriverPackage.isArm64SharedLibrary(elf(2, 1, 3, 62, 0), 20), "x86_64 ELF");
        check(!DriverPackage.isArm64SharedLibrary(elf(2, 1, 3, 40, 0), 20), "32-bit ARM ELF");

        // Stem sanitization checks
        check(
                DriverPackage.sanitizeStem("turnip_mrpurple_T23.adpkg.zip")
                        .equals("turnip_mrpurple_T23"),
                "Strip .adpkg.zip");
        check(DriverPackage.sanitizeStem("My Driver (v25).ZIP").equals("My_Driver__v25"), "Sanitize");
        check(DriverPackage.sanitizeStem("...zip").equals("driver"), "Empty stem fallback");
        check(DriverPackage.sanitizeStem(null).equals("driver"), "Null stem fallback");
        check(DriverPackage.sanitizeStem("a".repeat(120) + ".zip").length() == 70, "Truncate stem");

        // meta.json parser checks
        check(
                "libturnip_custom.so"
                        .equals(
                                DriverPackage.parseMetaLibraryName(
                                        "{\"schemaVersion\":1,\"name\":\"Turnip\",\"libraryName\":\"libturnip_custom.so\"}")),
                "Parse standard meta.json");
        check(
                "sub/lib.so"
                        .equals(
                                DriverPackage.parseMetaLibraryName(
                                        "{\"libraryName\": \"sub\\/lib.so\"}")),
                "Parse escaped slash in meta.json");
        check(DriverPackage.parseMetaLibraryName("{\"name\":\"none\"}") == null, "Missing key");
        check(DriverPackage.parseMetaLibraryName("{\"libraryName\":\"\"}") == null, "Empty value");

        Path root = Files.createTempDirectory("driver-package-test-");
        File cacheDir = root.resolve("cache").toFile();
        File driversDir = root.resolve("drivers").toFile();
        try {
            // 1. Valid meta.json with a non-"vulkan" library filename is accepted and copied verbatim
            Map<String, byte[]> metaEntries = new LinkedHashMap<>();
            metaEntries.put(
                    "meta.json",
                    "{\"schemaVersion\":1,\"libraryName\":\"freedreno_icd.so\"}"
                            .getBytes(StandardCharsets.UTF_8));
            metaEntries.put("freedreno_icd.so", arm64So(128));
            byte[] metaZip = makeZip(metaEntries);
            String id1 =
                    DriverPackage.install(
                            new ByteArrayInputStream(metaZip),
                            "Turnip-26.adpkg.zip",
                            cacheDir,
                            driversDir);
            check(id1.startsWith("Turnip-26-") && id1.length() == "Turnip-26-".length() + 8, "ID1");
            File out1 = new File(driversDir, id1 + ".zip");
            check(out1.isFile(), "Installed file exists");
            check(Arrays.equals(Files.readAllBytes(out1.toPath()), metaZip), "Copied verbatim");

            // 2. Single-library ZIP without meta.json gets driver_name.txt synthesized
            Map<String, byte[]> singleEntries = new LinkedHashMap<>();
            singleEntries.put("vulkan.ad07xx.so", arm64So(64));
            byte[] singleZip = makeZip(singleEntries);
            String id2 =
                    DriverPackage.install(
                            new ByteArrayInputStream(singleZip),
                            "raw-driver.zip",
                            cacheDir,
                            driversDir);
            File out2 = new File(driversDir, id2 + ".zip");
            try (ZipFile z = new ZipFile(out2)) {
                ZipEntry marker = z.getEntry("driver_name.txt");
                check(marker != null, "Synthesized driver_name.txt");
                String txt = new String(z.getInputStream(marker).readAllBytes(), StandardCharsets.UTF_8);
                check("vulkan.ad07xx.so".equals(txt), "driver_name.txt content");
                check(z.getEntry("vulkan.ad07xx.so") != null, "Library preserved");
            }

            // 3. Valid driver_name.txt package accepted
            Map<String, byte[]> txtEntries = new LinkedHashMap<>();
            txtEntries.put("driver_name.txt", "  libcustom.so\n".getBytes(StandardCharsets.UTF_8));
            txtEntries.put("libcustom.so", arm64So(32));
            String id3 =
                    DriverPackage.install(
                            new ByteArrayInputStream(makeZip(txtEntries)),
                            "txt-driver.zip",
                            cacheDir,
                            driversDir);
            check(new File(driversDir, id3 + ".zip").isFile(), "driver_name.txt package installed");

            // 4. Reject bad meta.json (missing library or non-ARM64 library or traversal)
            Map<String, byte[]> badMetaMissing = new LinkedHashMap<>();
            badMetaMissing.put(
                    "meta.json",
                    "{\"libraryName\":\"missing.so\"}".getBytes(StandardCharsets.UTF_8));
            badMetaMissing.put("vulkan.adreno.so", arm64So(16));
            expectReject(
                    makeZip(badMetaMissing),
                    "bad.zip",
                    cacheDir,
                    driversDir,
                    DriverPackage.MAX_ZIP_BYTES,
                    DriverPackage.MAX_EXPANDED_BYTES,
                    DriverPackage.MAX_ENTRIES,
                    "meta.json referencing missing library");

            Map<String, byte[]> badMetaArch = new LinkedHashMap<>();
            badMetaArch.put(
                    "meta.json",
                    "{\"libraryName\":\"vulkan.x86.so\"}".getBytes(StandardCharsets.UTF_8));
            badMetaArch.put("vulkan.x86.so", elf(2, 1, 3, 62, 16));
            expectReject(
                    makeZip(badMetaArch),
                    "bad-arch.zip",
                    cacheDir,
                    driversDir,
                    DriverPackage.MAX_ZIP_BYTES,
                    DriverPackage.MAX_EXPANDED_BYTES,
                    DriverPackage.MAX_ENTRIES,
                    "meta.json referencing x86_64 library");

            Map<String, byte[]> badMetaTraversal = new LinkedHashMap<>();
            badMetaTraversal.put(
                    "meta.json",
                    "{\"libraryName\":\"../evil.so\"}".getBytes(StandardCharsets.UTF_8));
            badMetaTraversal.put("vulkan.adreno.so", arm64So(16));
            expectReject(
                    makeZip(badMetaTraversal),
                    "bad-trav.zip",
                    cacheDir,
                    driversDir,
                    DriverPackage.MAX_ZIP_BYTES,
                    DriverPackage.MAX_EXPANDED_BYTES,
                    DriverPackage.MAX_ENTRIES,
                    "meta.json traversal");

            // 5. Reject multiple Vulkan libraries without marker, or whitespace path without meta
            Map<String, byte[]> multi = new LinkedHashMap<>();
            multi.put("vulkan.a.so", arm64So(16));
            multi.put("vulkan.b.so", arm64So(16));
            expectReject(
                    makeZip(multi),
                    "multi.zip",
                    cacheDir,
                    driversDir,
                    DriverPackage.MAX_ZIP_BYTES,
                    DriverPackage.MAX_EXPANDED_BYTES,
                    DriverPackage.MAX_ENTRIES,
                    "multiple vulkan libraries without marker");

            Map<String, byte[]> spaced = new LinkedHashMap<>();
            spaced.put("my driver/vulkan.adreno.so", arm64So(16));
            expectReject(
                    makeZip(spaced),
                    "spaced.zip",
                    cacheDir,
                    driversDir,
                    DriverPackage.MAX_ZIP_BYTES,
                    DriverPackage.MAX_EXPANDED_BYTES,
                    DriverPackage.MAX_ENTRIES,
                    "whitespace path without meta.json");

            // 6. Reject traversal entry and duplicate entry
            Map<String, byte[]> travEntry = new LinkedHashMap<>();
            travEntry.put("../vulkan.so", arm64So(16));
            expectReject(
                    makeZip(travEntry),
                    "trav.zip",
                    cacheDir,
                    driversDir,
                    DriverPackage.MAX_ZIP_BYTES,
                    DriverPackage.MAX_EXPANDED_BYTES,
                    DriverPackage.MAX_ENTRIES,
                    "zip entry path traversal");

            // Build a raw ZIP containing two entries with identical names by renaming "vulkan2.so"
            // to "vulkan1.so" in both local file header and central directory (filename is outside CRC).
            Map<String, byte[]> dupBase = new LinkedHashMap<>();
            dupBase.put("vulkan1.so", arm64So(16));
            dupBase.put("vulkan2.so", arm64So(16));
            byte[] dupBytes = makeZip(dupBase);
            String dupStr = new String(dupBytes, StandardCharsets.ISO_8859_1);
            int replacements = 0;
            for (int pos = dupStr.indexOf("vulkan2.so"); pos >= 0; pos = dupStr.indexOf("vulkan2.so", pos + 1)) {
                dupBytes[pos + 6] = '1';
                replacements++;
            }
            check(replacements == 2, "Patched both local and central headers for duplicate entry");
            expectReject(
                    dupBytes,
                    "dup.zip",
                    cacheDir,
                    driversDir,
                    DriverPackage.MAX_ZIP_BYTES,
                    DriverPackage.MAX_EXPANDED_BYTES,
                    DriverPackage.MAX_ENTRIES,
                    "duplicate zip entry");

            // 7. Reject cumulative multi-entry expansion (zip bomb across entries)
            Map<String, byte[]> bombEntries = new LinkedHashMap<>();
            bombEntries.put("vulkan.adreno.so", arm64So(4000));
            bombEntries.put("blob1.bin", new byte[4000]);
            bombEntries.put("blob2.bin", new byte[4000]);
            expectReject(
                    makeZip(bombEntries),
                    "bomb.zip",
                    cacheDir,
                    driversDir,
                    1024 * 1024,
                    8000,
                    DriverPackage.MAX_ENTRIES,
                    "cumulative expanded size limit");

            // 8. Reject entry count limit & compressed size limit
            expectReject(
                    makeZip(bombEntries),
                    "many.zip",
                    cacheDir,
                    driversDir,
                    1024 * 1024,
                    1024 * 1024,
                    2,
                    "max entry count");
            expectReject(
                    singleZip,
                    "big.zip",
                    cacheDir,
                    driversDir,
                    10,
                    1024 * 1024,
                    DriverPackage.MAX_ENTRIES,
                    "max compressed size");

            // 9. Ensure no leftover temp files in cache or drivers dirs
            File[] cacheLeft = cacheDir.listFiles();
            check(cacheLeft == null || cacheLeft.length == 0, "Cache dir clean");
            File[] partLeft = driversDir.listFiles((d, name) -> name.endsWith(".part"));
            check(partLeft == null || partLeft.length == 0, "No leftover .part files");

            System.out.println(
                    "PASS: path safety, ELF64/ARM64/ET_DYN checks, meta.json/driver_name.txt"
                        + " validation, single-library normalization, cumulative expansion/entry/size"
                        + " limits, atomic install");
        } finally {
            deleteTree(root.toFile());
        }
    }

    private static void deleteTree(File f) {
        if (f == null || !f.exists())
            return;
        File[] children = f.listFiles();
        if (children != null) {
            for (File child : children)
                deleteTree(child);
        }
        f.delete();
    }
}
