// SPDX-License-Identifier: GPL-2.0-or-later
package io.github.vitarecomps.frontend;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

public final class NovaTranslationTest {
    private static final String CPK = "NOVA_FileList_Vita_patch.cpk";

    public static void main(String[] args) throws IOException {
        String page = "<a href='https://mega.nz/example'>Patch ZIP (MEGA)</a>"
            + "<a class='button' href='/downloads/English%20Patch.zip'>Patch ZIP (Direct)</a>";
        check(NovaTranslation.patchUrl(page).toString().equals("https://arks-layer.com/downloads/English%20Patch.zip"));
        rejects(() -> NovaTranslation.patchUrl("<a href='//elsewhere.invalid/file.zip'>Patch ZIP (Direct)</a>"));
        rejects(() -> NovaTranslation.patchUrl("<a href='patch.zip'>Patch ZIP (MEGA)</a>"));

        Path root = Files.createTempDirectory("nova-translation-test");
        try {
            Path archive = root.resolve("patch.zip");
            Path destination = root.resolve("installed");
            Files.createDirectories(destination);
            Path patch = destination.resolve(CPK);
            Files.writeString(patch, "CPK old");

            writeArchive(archive, "CPK English", "../../" + CPK);
            NovaTranslation.installArchive(archive, destination);
            check(Files.readString(patch).equals("CPK English") && !Files.exists(root.resolve(CPK)));

            writeArchive(archive, "<html>", CPK);
            rejects(() -> NovaTranslation.installArchive(archive, destination));
            writeArchive(archive, "CPK duplicate", CPK, "rePatch/PCSG00351/" + CPK);
            rejects(() -> NovaTranslation.installArchive(archive, destination));
            Files.writeString(archive, "not a ZIP");
            rejects(() -> NovaTranslation.installArchive(archive, destination));
            check(Files.readString(patch).equals("CPK English") && !Files.exists(destination.resolve(".nova-english.part")));
        } finally {
            try (var paths = Files.walk(root)) {
                for (Path path : paths.sorted(Comparator.reverseOrder()).toList())
                    Files.delete(path);
            }
        }
        System.out.println("NovaTranslationTest passed");
    }

    private static void writeArchive(Path archive, String contents, String... names) throws IOException {
        try (ZipOutputStream zip = new ZipOutputStream(Files.newOutputStream(archive))) {
            for (String name : names) {
                zip.putNextEntry(new ZipEntry(name));
                zip.write(contents.getBytes(java.nio.charset.StandardCharsets.UTF_8));
                zip.closeEntry();
            }
        }
    }

    private static void check(boolean passed) {
        if (!passed)
            throw new AssertionError();
    }

    private interface Checked {
        void run() throws IOException;
    }

    private static void rejects(Checked task) {
        try {
            task.run();
            throw new AssertionError("Expected IOException");
        } catch (IOException expected) {
            // A rejected download must leave any installed patch intact.
        }
    }
}
