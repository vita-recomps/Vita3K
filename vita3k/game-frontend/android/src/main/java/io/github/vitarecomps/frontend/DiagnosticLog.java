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

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.charset.StandardCharsets;
import java.util.regex.Pattern;

/** Reads an existing log only when a report is requested. Does not change the source file. */
final class DiagnosticLog {
    private static final Pattern KEY_LINE =
            Pattern.compile(
                    ".*(zrif|license.?key|licence.?key|rif.?key).*",
                    Pattern.CASE_INSENSITIVE | Pattern.DOTALL);
    // The Ad Hoc logs carry the player's own addresses at the default log level: resolved and
    // learned peers as IPv4 (net_utils.cpp, p2psocket.cpp), and a peer that did not resolve as
    // the hostname it was typed with. A report is meant for a public issue, so any line holding
    // an IPv4 goes, and so does any network-context line with a hostname-like token or naming
    // an unresolved peer.
    // Vita3K's native log prefix includes milliseconds, which can look like part of a hostname.
    private static final Pattern NATIVE_LOG_PREFIX =
            Pattern.compile("^\\[\\d{2}:\\d{2}:\\d{2}\\.\\d{3}\\] \\|[A-Z]\\| \\[[^\\]]*\\]: ");
    private static final Pattern NETWORK_CONTEXT =
            Pattern.compile("ad hoc|adhoc|peer|p2p|multiplayer|broadcast", Pattern.CASE_INSENSITIVE);
    private static final Pattern IPV4 =
            Pattern.compile("\\b\\d{1,3}\\.\\d{1,3}\\.\\d{1,3}\\.\\d{1,3}\\b");
    private static final Pattern HOSTNAME =
            Pattern.compile("\\b[A-Za-z0-9][A-Za-z0-9-]*(?:\\.[A-Za-z0-9-]+)+\\b");
    // "Ad Hoc Play: peer <host> doesn't resolve to an IPv4 address": the host may be a bare
    // name without a dot, which HOSTNAME would not catch.
    private static final Pattern UNRESOLVED_PEER =
            Pattern.compile("\\bpeer\\s+\\S+\\s+doesn't resolve\\b", Pattern.CASE_INSENSITIVE);

    static String tail(File file, int limit) throws IOException {
        if (limit <= 0) throw new IllegalArgumentException("limit must be positive");
        try (RandomAccessFile in = new RandomAccessFile(file, "r")) {
            long end = in.length();
            long start = Math.max(0, end - limit);
            boolean partial = false;
            if (start > 0) {
                in.seek(start - 1);
                partial = in.read() != '\n';
            }
            in.seek(start);
            byte[] bytes = new byte[(int) (end - start)];
            in.readFully(bytes);
            String text = new String(bytes, StandardCharsets.UTF_8);
            if (partial) {
                int newline = text.indexOf('\n');
                text = newline >= 0 ? text.substring(newline + 1) : "";
            }
            return redact(text);
        }
    }

    /** Omits the lines that could carry a licence key or an Ad Hoc address, wherever the text came from. */
    static String redact(String text) {
        StringBuilder redacted = new StringBuilder();
        for (String line : text.split("\n")) {
            String replacement = line;
            if (KEY_LINE.matcher(line).matches())
                replacement = "[key line omitted]";
            else if (hasNetworkAddress(line))
                replacement = "[network line omitted]";
            redacted.append(replacement).append('\n');
        }
        return redacted.toString();
    }

    private static boolean hasNetworkAddress(String line) {
        if (IPV4.matcher(line).find())
            return true;
        String message = NATIVE_LOG_PREFIX.matcher(line).replaceFirst("");
        return NETWORK_CONTEXT.matcher(message).find()
                && (HOSTNAME.matcher(message).find() || UNRESOLVED_PEER.matcher(message).find());
    }

    /** Keeps only allowlisted [section] key = value entries from a redacted INI snapshot. */
    static String filterIniAllowlist(String redactedIni, String[][] allowlist) {
        String section = "";
        String written = null;
        StringBuilder kept = new StringBuilder();
        for (String line : redactedIni.split("\n")) {
            String trimmed = line.trim();
            if (trimmed.equals("[network line omitted]") || trimmed.equals("[key line omitted]"))
                continue;
            if (trimmed.startsWith("[") && trimmed.endsWith("]")) {
                section = trimmed;
                continue;
            }
            if (trimmed.isEmpty() || trimmed.startsWith(";") || trimmed.startsWith("#"))
                continue;
            int equals = trimmed.indexOf('=');
            if (equals <= 0)
                continue;
            String key = trimmed.substring(0, equals).trim().toLowerCase(java.util.Locale.US);
            for (String[] allowed : allowlist) {
                if (section.equalsIgnoreCase("[" + allowed[0] + "]") && key.equals(allowed[1])) {
                    if (!allowed[0].equals(written)) {
                        kept.append('[').append(allowed[0]).append("]\n");
                        written = allowed[0];
                    }
                    kept.append(trimmed).append('\n');
                }
            }
        }
        return kept.toString();
    }
}
