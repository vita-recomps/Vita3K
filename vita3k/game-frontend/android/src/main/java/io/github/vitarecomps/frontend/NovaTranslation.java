// SPDX-License-Identifier: GPL-2.0-or-later
package io.github.vitarecomps.frontend;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.URI;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import javax.net.ssl.HttpsURLConnection;

final class NovaTranslation {
    private static final URI PAGE = URI.create("https://arks-layer.com/nova.html");
    private static final long ARCHIVE_LIMIT = 1024L * 1024 * 1024;

    enum Download {
        PATCH("English patch", "Patch", "ZIP", "NOVA_FileList_Vita_patch.cpk"),
        CUTSCENES("Subtitled cutscenes", "Cutscene", "CPK", "NOVA_FileList_Vita_movie.cpk");

        final String label;
        final String file;
        final Pattern directLink;

        Download(String label, String linkName, String format, String file) {
            this.label = label;
            this.file = file;
            directLink = Pattern.compile(
                "<a\\b[^>]*?\\s+href\\s*=\\s*([\"'])([^\"'<>]+)\\1[^>]*>\\s*" + linkName
                    + "\\s+" + format + "\\s*\\(direct\\)\\s*</a\\s*>",
                Pattern.CASE_INSENSITIVE | Pattern.DOTALL);
        }
    }

    private NovaTranslation() {}

    static synchronized void install(Path game, Path cache, Download content) throws IOException {
        Path page = cache.resolve("nova-translation.html");
        Path archive = cache.resolve("nova-translation.zip");
        Path destination = game.resolve("fs/ux0/rePatch/PCSG00351");
        try {
            download(PAGE, page, 1024 * 1024);
            URI url = directUrl(new String(Files.readAllBytes(page), StandardCharsets.UTF_8), content);
            if (content == Download.PATCH) {
                download(url, archive, ARCHIVE_LIMIT);
                installArchive(archive, destination);
            } else {
                Files.createDirectories(destination);
                Path staged = destination.resolve(".nova-cutscenes.part");
                try {
                    download(url, staged, ARCHIVE_LIMIT);
                    installCutscenes(staged, destination);
                } finally {
                    Files.deleteIfExists(staged);
                }
            }
        } finally {
            Files.deleteIfExists(page);
            Files.deleteIfExists(archive);
        }
    }

    static URI directUrl(String html, Download content) throws IOException {
        Matcher match = content.directLink.matcher(html);
        if (!match.find())
            throw new IOException("Arks-Layer’s direct download link is unavailable.");
        return official(PAGE, match.group(2).replace("&amp;", "&"));
    }

    private static URI official(URI base, String link) throws IOException {
        try {
            URI url = base.resolve(link);
            if ("https".equals(url.getScheme()) && "arks-layer.com".equalsIgnoreCase(url.getRawAuthority()))
                return url;
        } catch (IllegalArgumentException ignored) {
            // Report malformed links and links to other hosts together.
        }
        throw new IOException("The download link must point to https://arks-layer.com.");
    }

    private static void download(URI url, Path file, long limit) throws IOException {
        for (int redirects = 0; redirects < 5; redirects++) {
            HttpsURLConnection connection = (HttpsURLConnection) url.toURL().openConnection();
            try {
                connection.setInstanceFollowRedirects(false);
                connection.setConnectTimeout(30_000);
                connection.setReadTimeout(60_000);
                connection.setRequestProperty("User-Agent", "Re-NOVA Setup/1.0");
                connection.setRequestProperty("Accept-Encoding", "identity");
                int status = connection.getResponseCode();
                if (status == 301 || status == 302 || status == 303 || status == 307 || status == 308) {
                    String location = connection.getHeaderField("Location");
                    if (location == null)
                        throw new IOException("Arks-Layer sent a redirect without a destination.");
                    url = official(url, location);
                    continue;
                }
                if (status != 200)
                    throw new IOException("Arks-Layer returned HTTP " + status + ".");
                long expected = connection.getContentLengthLong();
                if (expected > limit)
                    throw new IOException("The download exceeds its size limit.");
                try (InputStream input = connection.getInputStream(); OutputStream output = Files.newOutputStream(file)) {
                    long bytes = copy(input, output, limit, null);
                    if (expected >= 0 && bytes != expected)
                        throw new IOException("The download was incomplete.");
                }
                return;
            } finally {
                connection.disconnect();
            }
        }
        throw new IOException("Arks-Layer sent too many redirects.");
    }

    static void installArchive(Path archive, Path destination) throws IOException {
        try (ZipFile zip = new ZipFile(archive.toFile())) {
            List<ZipEntry> patches = new ArrayList<>();
            zip.stream().filter(entry -> !entry.isDirectory()).forEach(entry -> {
                String name = entry.getName().replace('\\', '/');
                if (Download.PATCH.file.equalsIgnoreCase(name.substring(name.lastIndexOf('/') + 1)))
                    patches.add(entry);
            });
            if (patches.size() != 1)
                throw new IOException("The ZIP must contain one English patch CPK.");
            ZipEntry patch = patches.get(0);
            if (patch.getSize() < 4 || patch.getSize() > ARCHIVE_LIMIT)
                throw new IOException("The English patch has an invalid size.");
            Files.createDirectories(destination);
            Path staged = destination.resolve(".nova-english.part");
            try {
                try (InputStream input = zip.getInputStream(patch); OutputStream output = Files.newOutputStream(staged)) {
                    byte[] magic = readCpkHeader(input);
                    CRC32 crc = new CRC32();
                    crc.update(magic);
                    output.write(magic);
                    long bytes = magic.length + copy(input, output, patch.getSize() - magic.length, crc);
                    if (bytes != patch.getSize() || crc.getValue() != patch.getCrc())
                        throw new IOException("The English patch ZIP is damaged.");
                }
                replace(staged, destination.resolve(Download.PATCH.file));
            } finally {
                Files.deleteIfExists(staged);
            }
        }
    }

    static void installCutscenes(Path staged, Path destination) throws IOException {
        try (InputStream input = Files.newInputStream(staged)) {
            readCpkHeader(input);
        }
        replace(staged, destination.resolve(Download.CUTSCENES.file));
    }

    private static byte[] readCpkHeader(InputStream input) throws IOException {
        byte[] magic = new byte[4];
        for (int i = 0; i < magic.length; i++) {
            int value = input.read();
            if (value < 0)
                throw new IOException("The CPK was incomplete.");
            magic[i] = (byte) value;
        }
        if (!"CPK ".equals(new String(magic, StandardCharsets.US_ASCII)))
            throw new IOException("The download is not a CPK.");
        return magic;
    }

    private static void replace(Path staged, Path destination) throws IOException {
        Files.move(staged, destination, StandardCopyOption.ATOMIC_MOVE, StandardCopyOption.REPLACE_EXISTING);
    }

    private static long copy(InputStream input, OutputStream output, long limit, CRC32 crc) throws IOException {
        byte[] buffer = new byte[64 * 1024];
        long total = 0;
        for (int count; (count = input.read(buffer)) != -1;) {
            total += count;
            if (total > limit)
                throw new IOException("The file exceeds its size limit.");
            if (crc != null)
                crc.update(buffer, 0, count);
            output.write(buffer, 0, count);
        }
        return total;
    }
}
