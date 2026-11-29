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

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.AtomicMoveNotSupportedException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

/**
 * Pure-Java validator and installer for custom Android Vulkan driver ZIP packages
 * (libadrenotools packages consumed by game-frontend/android.cpp and util/android_driver.cpp).
 */
final class DriverPackage {
    static final long MAX_ZIP_BYTES = 128L * 1024 * 1024;
    static final long MAX_EXPANDED_BYTES = 512L * 1024 * 1024;
    static final int MAX_ENTRIES = 2048;
    static final int MAX_PATH_LENGTH = 240;
    static final int MAX_META_BYTES = 64 * 1024;
    static final int MAX_STEM_LENGTH = 70;

    private static final int ELF_HEADER_BYTES = 20;
    private static final int ELF_CLASS_64 = 2;
    private static final int ELF_DATA_LSB = 1;
    private static final int ELF_TYPE_DYN = 3;
    private static final int ELF_MACHINE_AARCH64 = 183;

    private DriverPackage() {}

    static boolean isSafeEntryPath(String path) {
        if (path == null || path.isEmpty() || path.length() > MAX_PATH_LENGTH)
            return false;
        if (path.startsWith("/") || path.indexOf('\\') >= 0 || path.indexOf(':') >= 0)
            return false;
        for (int i = 0; i < path.length(); i++) {
            char c = path.charAt(i);
            if (c < 0x20 || c == 0x7f)
                return false;
        }
        String trimmed = path.endsWith("/") ? path.substring(0, path.length() - 1) : path;
        if (trimmed.isEmpty() || trimmed.endsWith("/"))
            return false;
        for (String part : trimmed.split("/", -1)) {
            if (part.isEmpty() || part.equals(".") || part.equals(".."))
                return false;
        }
        return true;
    }

    static boolean isArm64SharedLibrary(byte[] header, int length) {
        if (header == null || length < ELF_HEADER_BYTES)
            return false;
        if (header[0] != 0x7f || header[1] != 'E' || header[2] != 'L' || header[3] != 'F')
            return false;
        if (header[4] != ELF_CLASS_64 || header[5] != ELF_DATA_LSB)
            return false;
        int type = (header[16] & 0xff) | ((header[17] & 0xff) << 8);
        int machine = (header[18] & 0xff) | ((header[19] & 0xff) << 8);
        return type == ELF_TYPE_DYN && machine == ELF_MACHINE_AARCH64;
    }

    static String sanitizeStem(String displayName) {
        String stem = displayName == null ? "" : displayName;
        stem = stem.replaceFirst("(?i)(\\.adpkg)?\\.zip$", "");
        stem = stem.replaceAll("[^A-Za-z0-9._-]", "_");
        stem = trimEdgePunctuation(stem);
        if (stem.length() > MAX_STEM_LENGTH) {
            stem = trimEdgePunctuation(stem.substring(0, MAX_STEM_LENGTH));
        }
        return stem.isEmpty() ? "driver" : stem;
    }

    private static String trimEdgePunctuation(String s) {
        int start = 0;
        int end = s.length();
        while (start < end && isEdgePunctuation(s.charAt(start)))
            start++;
        while (end > start && isEdgePunctuation(s.charAt(end - 1)))
            end--;
        return s.substring(start, end);
    }

    private static boolean isEdgePunctuation(char c) {
        return c == '.' || c == '-' || c == '_';
    }

    private static boolean containsWhitespace(String s) {
        for (int i = 0; i < s.length(); i++) {
            if (Character.isWhitespace(s.charAt(i)))
                return true;
        }
        return false;
    }

    /**
     * Extracts the top-level or nested string value of "libraryName" from a meta.json document,
     * matching android_driver.cpp's lookup while handling JSON string escapes.
     */
    static String parseMetaLibraryName(String json) {
        if (json == null || json.isEmpty())
            return null;
        int len = json.length();
        int i = 0;
        while (i < len) {
            char c = json.charAt(i);
            if (c != '"') {
                i++;
                continue;
            }
            StringBuilder key = new StringBuilder();
            int afterKey = readJsonString(json, i, key);
            if (afterKey < 0)
                return null;
            i = afterKey;
            while (i < len && Character.isWhitespace(json.charAt(i)))
                i++;
            if (i < len && json.charAt(i) == ':') {
                i++;
                while (i < len && Character.isWhitespace(json.charAt(i)))
                    i++;
                if (key.toString().equals("libraryName")) {
                    if (i >= len || json.charAt(i) != '"')
                        return null;
                    StringBuilder value = new StringBuilder();
                    int afterVal = readJsonString(json, i, value);
                    if (afterVal < 0 || value.length() == 0)
                        return null;
                    return value.toString();
                }
            }
        }
        return null;
    }

    private static int readJsonString(String json, int quoteIndex, StringBuilder out) {
        int len = json.length();
        int i = quoteIndex + 1;
        while (i < len) {
            char c = json.charAt(i++);
            if (c == '"')
                return i;
            if (c == '\\') {
                if (i >= len)
                    return -1;
                char esc = json.charAt(i++);
                switch (esc) {
                    case '"': out.append('"'); break;
                    case '\\': out.append('\\'); break;
                    case '/': out.append('/'); break;
                    case 'b': out.append('\b'); break;
                    case 'f': out.append('\f'); break;
                    case 'n': out.append('\n'); break;
                    case 'r': out.append('\r'); break;
                    case 't': out.append('\t'); break;
                    case 'u':
                        if (i + 4 > len)
                            return -1;
                        try {
                            out.append((char) Integer.parseInt(json.substring(i, i + 4), 16));
                        } catch (NumberFormatException e) {
                            return -1;
                        }
                        i += 4;
                        break;
                    default:
                        return -1;
                }
            } else {
                out.append(c);
            }
        }
        return -1;
    }

    /** First whitespace-delimited token from driver_name.txt, matching C++ stream extraction. */
    static String parseDriverNameText(String text) {
        if (text == null)
            return null;
        int len = text.length();
        int start = 0;
        while (start < len && Character.isWhitespace(text.charAt(start)))
            start++;
        int end = start;
        while (end < len && !Character.isWhitespace(text.charAt(end)))
            end++;
        return end > start ? text.substring(start, end) : null;
    }

    private static String validateLibraryPath(String raw) {
        if (raw == null || raw.isEmpty() || raw.endsWith("/"))
            return null;
        return isSafeEntryPath(raw) ? raw : null;
    }

    static String install(InputStream input, String displayName, File cacheDir, File driversDir)
            throws IOException {
        return install(
                input,
                displayName,
                cacheDir,
                driversDir,
                MAX_ZIP_BYTES,
                MAX_EXPANDED_BYTES,
                MAX_ENTRIES);
    }

    static String install(
            InputStream input,
            String displayName,
            File cacheDir,
            File driversDir,
            long maxZipBytes,
            long maxExpandedBytes,
            int maxEntries)
            throws IOException {
        if (input == null)
            throw new IOException("Could not open the selected ZIP file.");
        if (!cacheDir.isDirectory() && !cacheDir.mkdirs())
            throw new IOException("Could not access temporary cache storage.");

        File incoming = File.createTempFile("driver-", ".zip", cacheDir);
        File part = null;
        try {
            MessageDigest digest;
            try {
                digest = MessageDigest.getInstance("SHA-256");
            } catch (NoSuchAlgorithmException e) {
                throw new IOException("SHA-256 is unavailable.", e);
            }

            long compressedBytes = 0;
            try (OutputStream out = new FileOutputStream(incoming)) {
                byte[] buf = new byte[65536];
                int n;
                while ((n = input.read(buf)) != -1) {
                    compressedBytes += n;
                    if (compressedBytes > maxZipBytes)
                        throw new IOException("Driver ZIP exceeds the maximum allowed size.");
                    digest.update(buf, 0, n);
                    out.write(buf, 0, n);
                }
            }
            if (compressedBytes == 0)
                throw new IOException("The selected ZIP file is empty.");

            String synthesizeDriverName;
            LinkedHashMap<String, ZipEntry> entries = new LinkedHashMap<>();
            try (ZipFile zip = new ZipFile(incoming)) {
                Set<String> arm64Libraries = new HashSet<>();
                List<String> vulkanSoEntries = new ArrayList<>();
                String metaJson = null;
                String driverNameTxt = null;
                long totalExpanded = 0;
                byte[] buf = new byte[65536];

                Enumeration<? extends ZipEntry> it = zip.entries();
                while (it.hasMoreElements()) {
                    ZipEntry entry = it.nextElement();
                    String name = entry.getName();
                    if (!isSafeEntryPath(name))
                        throw new IOException("Unsafe or invalid path in ZIP: " + name);
                    if (entries.containsKey(name))
                        throw new IOException("Duplicate entry in ZIP: " + name);
                    if (entries.size() >= maxEntries)
                        throw new IOException("ZIP contains too many entries.");
                    entries.put(name, entry);

                    if (entry.isDirectory())
                        continue;

                    boolean isSo = name.toLowerCase(Locale.ROOT).endsWith(".so");
                    boolean isMeta = name.equals("meta.json");
                    boolean isDriverTxt = name.equals("driver_name.txt");
                    byte[] elfHeader = isSo ? new byte[ELF_HEADER_BYTES] : null;
                    int elfHave = 0;
                    ByteArrayOutputStream metaBuf =
                            (isMeta || isDriverTxt) ? new ByteArrayOutputStream() : null;

                    try (InputStream entryIn = zip.getInputStream(entry)) {
                        int r;
                        while ((r = entryIn.read(buf)) != -1) {
                            totalExpanded += r;
                            if (totalExpanded > maxExpandedBytes)
                                throw new IOException(
                                        "Driver ZIP exceeds the maximum uncompressed size.");
                            if (elfHeader != null && elfHave < ELF_HEADER_BYTES) {
                                int copy = Math.min(r, ELF_HEADER_BYTES - elfHave);
                                System.arraycopy(buf, 0, elfHeader, elfHave, copy);
                                elfHave += copy;
                            }
                            if (metaBuf != null) {
                                if (metaBuf.size() + r > MAX_META_BYTES)
                                    throw new IOException(
                                            "Driver metadata file is unexpectedly large.");
                                metaBuf.write(buf, 0, r);
                            }
                        }
                    }

                    if (isSo) {
                        if (isArm64SharedLibrary(elfHeader, elfHave))
                            arm64Libraries.add(name);
                        if (name.toLowerCase(Locale.ROOT).contains("vulkan"))
                            vulkanSoEntries.add(name);
                    }
                    if (isMeta)
                        metaJson = metaBuf.toString(StandardCharsets.UTF_8.name());
                    if (isDriverTxt)
                        driverNameTxt = metaBuf.toString(StandardCharsets.UTF_8.name());
                }

                if (metaJson != null) {
                    String lib = validateLibraryPath(parseMetaLibraryName(metaJson));
                    if (lib == null)
                        throw new IOException("meta.json has a missing or invalid libraryName.");
                    ZipEntry target = entries.get(lib);
                    if (target == null || target.isDirectory())
                        throw new IOException(
                                "meta.json references a library missing from the ZIP: " + lib);
                    if (!arm64Libraries.contains(lib))
                        throw new IOException(
                                "The library named in meta.json is not an ARM64 shared library.");
                    synthesizeDriverName = null;
                } else if (driverNameTxt != null) {
                    String lib = validateLibraryPath(parseDriverNameText(driverNameTxt));
                    if (lib == null)
                        throw new IOException("driver_name.txt has a missing or invalid library path.");
                    ZipEntry target = entries.get(lib);
                    if (target == null || target.isDirectory())
                        throw new IOException(
                                "driver_name.txt references a library missing from the ZIP: " + lib);
                    if (!arm64Libraries.contains(lib))
                        throw new IOException(
                                "The library named in driver_name.txt is not an ARM64 shared library.");
                    synthesizeDriverName = null;
                } else {
                    if (vulkanSoEntries.isEmpty())
                        throw new IOException("No Vulkan shared library (.so) found in the ZIP.");
                    for (String candidate : vulkanSoEntries) {
                        if (!arm64Libraries.contains(candidate))
                            throw new IOException(
                                    "Vulkan library is not an ARM64 shared library: " + candidate);
                    }
                    if (vulkanSoEntries.size() != 1)
                        throw new IOException(
                                "Multiple Vulkan libraries found without meta.json or"
                                    + " driver_name.txt.");
                    String single = vulkanSoEntries.get(0);
                    if (containsWhitespace(single))
                        throw new IOException(
                                "Vulkan library path cannot contain whitespace without meta.json.");
                    synthesizeDriverName = single;
                }

                if (!driversDir.isDirectory() && !driversDir.mkdirs())
                    throw new IOException("Could not create the drivers directory.");

                part = File.createTempFile(".driver-", ".part", driversDir);
                if (synthesizeDriverName == null) {
                    copyFile(incoming, part);
                } else {
                    writeNormalizedZip(zip, entries, synthesizeDriverName, part, maxExpandedBytes);
                }
            }

            StringBuilder hex = new StringBuilder();
            for (byte b : digest.digest())
                hex.append(String.format(Locale.ROOT, "%02x", b & 0xff));
            String id = sanitizeStem(displayName) + "-" + hex.substring(0, 8);
            Path destination = new File(driversDir, id + ".zip").toPath();
            moveIntoPlace(part.toPath(), destination);
            part = null;
            return id;
        } finally {
            incoming.delete();
            if (part != null)
                part.delete();
        }
    }

    private static void copyFile(File source, File destination) throws IOException {
        try (InputStream in = new FileInputStream(source);
                OutputStream out = new FileOutputStream(destination)) {
            byte[] buf = new byte[65536];
            int r;
            while ((r = in.read(buf)) != -1)
                out.write(buf, 0, r);
        }
    }

    private static void writeNormalizedZip(
            ZipFile zip,
            LinkedHashMap<String, ZipEntry> entries,
            String driverLibraryName,
            File destination,
            long maxExpandedBytes)
            throws IOException {
        long totalCopied = 0;
        byte[] buf = new byte[65536];
        try (ZipOutputStream out = new ZipOutputStream(new FileOutputStream(destination))) {
            for (Map.Entry<String, ZipEntry> item : entries.entrySet()) {
                String name = item.getKey();
                ZipEntry source = item.getValue();
                out.putNextEntry(new ZipEntry(name));
                if (!source.isDirectory()) {
                    try (InputStream in = zip.getInputStream(source)) {
                        int r;
                        while ((r = in.read(buf)) != -1) {
                            totalCopied += r;
                            if (totalCopied > maxExpandedBytes)
                                throw new IOException(
                                        "Driver ZIP exceeds the maximum uncompressed size.");
                            out.write(buf, 0, r);
                        }
                    }
                }
                out.closeEntry();
            }
            out.putNextEntry(new ZipEntry("driver_name.txt"));
            out.write(driverLibraryName.getBytes(StandardCharsets.UTF_8));
            out.closeEntry();
        }
    }

    private static void moveIntoPlace(Path source, Path destination) throws IOException {
        try {
            Files.move(source, destination, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
        } catch (AtomicMoveNotSupportedException e) {
            Files.move(source, destination, StandardCopyOption.REPLACE_EXISTING);
        }
    }
}
