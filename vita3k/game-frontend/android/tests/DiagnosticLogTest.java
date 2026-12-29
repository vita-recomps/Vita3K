package io.github.vitarecomps.frontend;

import java.nio.file.*;

public class DiagnosticLogTest {
    public static void main(String[] args) throws Exception {
        Path f = Files.createTempFile("diagnostic-tail-", ".txt");
        try {
            String text = "header\nZRiF=secret\nlicence_key: secret\r\nnormal tail\n";
            Files.writeString(f, text);
            String out = DiagnosticLog.tail(f.toFile(), 192 * 1024);
            if (out.contains("secret") || !out.contains("normal tail"))
                throw new AssertionError("redaction");
            if (!Files.readString(f).equals(text)) throw new AssertionError("modified input");
            Files.writeString(f, "x".repeat(200000) + "\nLAST\n");
            out = DiagnosticLog.tail(f.toFile(), 100);
            if (!out.equals("LAST\n")) throw new AssertionError("tail boundary");
            Files.writeString(f, "x".repeat(200000));
            if (!DiagnosticLog.tail(f.toFile(), 100).equals("\n"))
                throw new AssertionError("partial line");
            Files.writeString(f, "discard\nFIRST\nLAST\n");
            if (!DiagnosticLog.tail(f.toFile(), 11).equals("FIRST\nLAST\n"))
                throw new AssertionError("lost complete line after cutoff newline");
            Files.writeString(f, "discard\r\nFIRST\r\nLAST\r\n");
            if (!DiagnosticLog.tail(f.toFile(), 13).equals("FIRST\r\nLAST\r\n"))
                throw new AssertionError("lost complete CRLF line");
            Files.writeString(f, "prefix\n\u00e7\u00e3o\nLAST\n");
            if (!DiagnosticLog.tail(f.toFile(), 9).equals("LAST\n"))
                throw new AssertionError("partial UTF-8 line");
            try {
                DiagnosticLog.tail(f.toFile(), 0);
                throw new AssertionError("accepted invalid limit");
            } catch (IllegalArgumentException expected) {
            }
            if (!DiagnosticLog.redact("a\nZRiF=secret\nb\n").equals("a\n[key line omitted]\nb\n"))
                throw new AssertionError("redact helper");
            if (!DiagnosticLog.redact("").equals("\n"))
                throw new AssertionError("redact empty text");
            // peer addresses stay out of a report meant for a public issue
            if (!DiagnosticLog.redact("Ad Hoc Play: peers 10.0.0.5, 192.168.1.9 ([multiplayer] peers)\n")
                    .equals("[network line omitted]\n"))
                throw new AssertionError("resolved peers");
            if (!DiagnosticLog.redact("Ad Hoc Play: peer myhost.tailnet.ts.net doesn't resolve to an IPv4 address\n")
                    .equals("[network line omitted]\n"))
                throw new AssertionError("dotted unresolved peer");
            if (!DiagnosticLog.redact("Ad Hoc Play: peer psp1 doesn't resolve to an IPv4 address\n")
                    .equals("[network line omitted]\n"))
                throw new AssertionError("bare unresolved peer");
            if (!DiagnosticLog.redact("P2P send socket 3: 512 bytes to 10.0.0.5:9000 (peer): aabbcc\n")
                    .equals("[network line omitted]\n"))
                throw new AssertionError("p2p address");
            if (!DiagnosticLog.redact("Ad Hoc Play: a packet from 10.0.0.7, which now also gets this copy's broadcasts\n")
                    .equals("[network line omitted]\n"))
                throw new AssertionError("learned peer");
            String prefix = "[11:12:13.123] |I| [apply_settings]: ";
            String status = prefix + "Ad Hoc Play: every packet sent and received is logged ([debug] net_trace)";
            String module = "Loaded module app0:ux0:test/eboot.bin";
            if (!DiagnosticLog.redact(status + "\nTriggering adhoc thread\n" + module + "\n")
                    .equals(status + "\nTriggering adhoc thread\n" + module + "\n"))
                throw new AssertionError("address-free lines kept with native timestamp");
            Files.writeString(f, prefix + "Ad Hoc Play: peers host.test (192.0.2.17) ([multiplayer] peers)\r\n"
                    + prefix + "Ad Hoc Play: peer barehost doesn't resolve to an IPv4 address\r\n"
                    + status + "\r\n" + module + "\r\n");
            if (!DiagnosticLog.tail(f.toFile(), 192 * 1024)
                    .equals("[network line omitted]\n[network line omitted]\n" + status + "\r\n" + module + "\r\n"))
                throw new AssertionError("CRLF peer addresses redacted and other lines kept");
            // Redacted comment lines ([network line omitted]) must not clobber the active INI section
            String iniSample = "[debug]\n"
                    + "shader_blend = auto\n"
                    + "; Every Ad Hoc Play packet sent and received in ss-delta/vita3k.log, for a connection problem\n"
                    + "net_trace = false\n"
                    + "gpu = 0\n"
                    + "gpu_driver = system\n";
            Files.writeString(f, iniSample);
            String[][] allowlist = {
                { "debug", "shader_blend" },
                { "debug", "gpu" },
                { "debug", "gpu_driver" },
            };
            String filtered = DiagnosticLog.filterIniAllowlist(DiagnosticLog.tail(f.toFile(), 256 * 1024), allowlist);
            String expectedFiltered = "[debug]\nshader_blend = auto\ngpu = 0\ngpu_driver = system\n";
            if (!filtered.equals(expectedFiltered))
                throw new AssertionError("INI allowlist after redacted comment: got " + filtered);
            System.out.println(
                    "PASS: bounded tail, key-line redaction, input preserved, partial-line"
                            + " handling, invalid limit, redact helper, peer-address redaction, INI allowlist");
        } finally {
            Files.deleteIfExists(f);
        }
    }
}
