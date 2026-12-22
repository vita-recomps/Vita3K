// SPDX-License-Identifier: GPL-2.0-or-later
package io.github.vitarecomps.frontend;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;
import java.util.stream.Collectors;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

import static io.github.vitarecomps.frontend.NovaTranslation.Download.CUTSCENES;
import static io.github.vitarecomps.frontend.NovaTranslation.Download.PATCH;

public final class NovaTranslationTest {
    private static final String CPK = "NOVA_FileList_Vita_patch.cpk";

    public static void main(String[] args) throws IOException {
        String page = "<a href='https://mega.nz/example'>Patch ZIP (MEGA)</a>"
            + "<a class='button' href='/downloads/English%20Patch.zip'>Patch ZIP (Direct)</a>"
            + "<a href='/downloads/movies.cpk' class='button'>Cutscene CPK (Direct)</a>";
        check(NovaTranslation.directUrl(page, PATCH).toString().equals("https://arks-layer.com/downloads/English%20Patch.zip"));
        check(NovaTranslation.directUrl(page, CUTSCENES).toString().equals("https://arks-layer.com/downloads/movies.cpk"));
        rejects(() -> NovaTranslation.directUrl("<a href='//elsewhere.invalid/file.zip'>Patch ZIP (Direct)</a>", PATCH));
        rejects(() -> NovaTranslation.directUrl("<a href='patch.zip'>Patch ZIP (MEGA)</a>", PATCH));
        rejects(() -> NovaTranslation.directUrl("<a href='movies.cpk'>Cutscene CPK (MEGA)</a>", CUTSCENES));

        Path root = Files.createTempDirectory("nova-translation-test");
        try {
            Path archive = root.resolve("patch.zip");
            Path destination = root.resolve("installed");
            Files.createDirectories(destination);
            Path patch = destination.resolve(CPK);
            Files.write(patch, "CPK old".getBytes(StandardCharsets.UTF_8));

            writeArchive(archive, "CPK English", "../../" + CPK);
            NovaTranslation.installArchive(archive, destination);
            check(read(patch).equals("CPK English") && !Files.exists(root.resolve(CPK)));

            writeArchive(archive, "<html>", CPK);
            rejects(() -> NovaTranslation.installArchive(archive, destination));
            writeArchive(archive, "CPK duplicate", CPK, "rePatch/PCSG00351/" + CPK);
            rejects(() -> NovaTranslation.installArchive(archive, destination));
            Files.write(archive, "not a ZIP".getBytes(StandardCharsets.UTF_8));
            rejects(() -> NovaTranslation.installArchive(archive, destination));
            check(read(patch).equals("CPK English") && !Files.exists(destination.resolve(".nova-english.part")));

            Path movie = destination.resolve(CUTSCENES.file);
            Path staged = destination.resolve(".nova-cutscenes.part");
            Files.write(staged, "CPK English movies".getBytes(StandardCharsets.UTF_8));
            NovaTranslation.installCutscenes(staged, destination);
            check(read(movie).equals("CPK English movies") && !Files.exists(staged));
            Files.write(staged, "CPK".getBytes(StandardCharsets.UTF_8));
            rejects(() -> NovaTranslation.installCutscenes(staged, destination));
            check(read(movie).equals("CPK English movies") && read(patch).equals("CPK English"));
        } finally {
            try (var paths = Files.walk(root)) {
                for (Path path : paths.sorted(Comparator.reverseOrder()).collect(Collectors.toList()))
                    Files.delete(path);
            }
        }
        System.out.println("NovaTranslationTest passed");
    }

    private static String read(Path file) throws IOException {
        return new String(Files.readAllBytes(file), StandardCharsets.UTF_8);
    }

    private static void writeArchive(Path archive, String contents, String... names) throws IOException {
        try (ZipOutputStream zip = new ZipOutputStream(Files.newOutputStream(archive))) {
            for (String name : names) {
                zip.putNextEntry(new ZipEntry(name));
                zip.write(contents.getBytes(StandardCharsets.UTF_8));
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
