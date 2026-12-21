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

#include <util/crash_summary.h>
#include <util/log.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
// after Windows.h
#include <DbgHelp.h>
#endif

#include <csignal>
#include <cstdio>
#include <spdlog/async.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/dup_filter_sink.h>
#include <spdlog/sinks/msvc_sink.h>
#ifdef __ANDROID__
#include <spdlog/sinks/android_sink.h>
#else
#include <spdlog/sinks/stdout_color_sinks.h>
#endif

#include <chrono>
#include <functional>
#include <iostream>
#include <mutex>
#include <thread>
#include <vector>

namespace logging {

static const fs::path &LOG_FILE_NAME = "vita3k.log";
static const char *LOG_PATTERN = "%^[%H:%M:%S.%e] |%L| [%!]: %v%$";
static constexpr size_t ASYNC_LOG_QUEUE_SIZE = 65536;
static std::vector<spdlog::sink_ptr> sinks;
static std::once_flag s_async_logging_once;

static std::function<void(std::string, int)> s_log_callback;
static std::mutex s_log_callback_mutex;
static char s_terminate_reason[256]{};
#ifdef _WIN32
static wchar_t s_log_file_path[MAX_PATH * 2]{};
#endif

static void register_log_exception_handler();
static void rebuild_default_logger();

void flush() {
    spdlog::details::registry::instance().flush_all();
    // On an async logger, flush_all() only enqueues a flush message on the worker thread.
    // Wait briefly for the worker thread to drain and fflush() the log file before the
    // process terminates in a crash or std::terminate() handler.
    if (auto tp = spdlog::thread_pool()) {
        for (int i = 0; i < 50 && tp->queue_size() > 0; ++i) {
#ifdef _WIN32
            Sleep(5);
#else
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
#endif
        }
        // Give the worker thread a moment to finish the final fflush() after popping.
#ifdef _WIN32
        Sleep(15);
#else
        std::this_thread::sleep_for(std::chrono::milliseconds(15));
#endif
    }
}

template <typename Mutex>
class callback_sink final : public spdlog::sinks::base_sink<Mutex> {
protected:
    void sink_it_(const spdlog::details::log_msg &msg) override {
        std::function<void(std::string, int)> callback;
        {
            const std::lock_guard<std::mutex> lock(s_log_callback_mutex);
            callback = s_log_callback;
        }

        if (!callback)
            return;

        spdlog::memory_buf_t formatted;
        spdlog::sinks::base_sink<Mutex>::formatter_->format(msg, formatted);
        callback(fmt::to_string(formatted), static_cast<int>(msg.level));
    }

    void flush_() override {};
};

using callback_sink_mt = callback_sink<std::mutex>;

void set_log_callback(std::function<void(std::string, int)> cb) {
    const std::lock_guard<std::mutex> lock(s_log_callback_mutex);
    s_log_callback = std::move(cb);
}

ExitCode init(const Root &root_paths, bool use_stdout) {
    sinks.clear();
    if (use_stdout)
#ifdef __ANDROID__
        sinks.push_back(std::make_shared<spdlog::sinks::android_sink_mt>("Vita3K"));
#else
        sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
#endif

#ifndef __ANDROID__
    sinks.push_back(std::make_shared<callback_sink_mt>());
#endif

    if (add_sink(root_paths.get_log_path() / LOG_FILE_NAME) != Success)
        return InitConfigFailed;

    spdlog::set_error_handler([](const std::string &msg) {
        std::cerr << "spdlog error: " << msg << std::endl;
        assert(0);
    });

#ifdef _WIN32
    // set console codepage to UTF-8
    SetConsoleOutputCP(65001);
    SetConsoleTitle("Vita3K PSVita Emulator");
#endif

#ifdef __ANDROID__
    // needed, otherwise the log file contains nothing
    spdlog::flush_on(spdlog::level::trace);
#endif

    register_log_exception_handler();

    static std::terminate_handler old_terminate = nullptr;
    old_terminate = std::set_terminate([]() {
        try {
            auto eptr = std::current_exception();
            if (eptr) {
                std::rethrow_exception(eptr);
            } else {
                std::snprintf(s_terminate_reason, sizeof(s_terminate_reason), "Unhandled std::terminate()");
                LOG_CRITICAL("Unhandled 'std::terminate()' call");
            }
        } catch (const std::exception &e) {
            std::snprintf(s_terminate_reason, sizeof(s_terminate_reason), "Unhandled C++ exception: %.220s", e.what());
            LOG_CRITICAL("Unhandled C++ exception. {}", e.what());
        } catch (...) {
            std::snprintf(s_terminate_reason, sizeof(s_terminate_reason), "Unhandled C++ exception: UNKNOWN");
            LOG_CRITICAL("Unhandled C++ exception. UNKNOWN");
        }
        flush();
        if (old_terminate)
            old_terminate();
    });
    return Success;
}

void set_level(spdlog::level::level_enum log_level) {
    spdlog::set_level(log_level);
}

ExitCode add_sink(const fs::path &log_path) {
    try {
        sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(log_path.generic_path().native(), true));
    } catch (const spdlog::spdlog_ex &ex) {
        std::cerr << "File log initialization failed: " << ex.what() << std::endl;
        return InitConfigFailed;
    }

#ifdef _WIN32
    const auto native_path = log_path.native();
    if (native_path.size() < std::size(s_log_file_path)) {
        std::wmemcpy(s_log_file_path, native_path.c_str(), native_path.size());
        s_log_file_path[native_path.size()] = L'\0';
    }
#endif

#ifdef _MSC_VER
    sinks.push_back(std::make_shared<spdlog::sinks::msvc_sink_mt>());
#endif

    rebuild_default_logger();
    return Success;
}

void rebuild_default_logger() {
    std::call_once(s_async_logging_once, []() {
        spdlog::init_thread_pool(ASYNC_LOG_QUEUE_SIZE, 1);
    });

    auto duplicate_filter = std::make_shared<spdlog::sinks::dup_filter_sink_mt>(std::chrono::seconds(2));
    for (const auto &sink : sinks)
        duplicate_filter->add_sink(sink);

    auto logger = std::make_shared<spdlog::async_logger>(
        "vita3k logger",
        duplicate_filter,
        spdlog::thread_pool(),
        spdlog::async_overflow_policy::overrun_oldest);
    spdlog::set_default_logger(std::move(logger));
    spdlog::set_pattern(LOG_PATTERN);
    spdlog::flush_on(spdlog::level::err);
}

// log exceptions and flush log file on exceptions
#ifdef _WIN32
// Log the faulting thread's call stack (module+offset, plus the symbol when a
// PDB is found) so crashes inside drivers can be traced to their caller.
// Unwinding uses the OS unwind tables, which works without DbgHelp.
static bool stack_to_stderr = false;

static void log_stack_trace(const CONTEXT *ctx, char *summary_frames = nullptr, size_t summary_frames_size = 0, int max_summary_frames = 16) noexcept {
    const HANDLE process = GetCurrentProcess();
    static bool sym_ready = false;
    if (!sym_ready) {
        SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
        // fails with ERROR_INVALID_PARAMETER when something already initialized it
        sym_ready = SymInitialize(process, nullptr, TRUE) || GetLastError() == ERROR_INVALID_PARAMETER;
        if (sym_ready)
            SymRefreshModuleList(process);
    }

    if (summary_frames && summary_frames_size > 0)
        summary_frames[0] = '\0';
    size_t summary_len = 0;

    CONTEXT context = *ctx;
    alignas(SYMBOL_INFO) char symbol_buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME]{};
    SYMBOL_INFO *symbol = reinterpret_cast<SYMBOL_INFO *>(symbol_buffer);
#if defined(__aarch64__) || defined(_M_ARM64)
    auto &program_counter = context.Pc;
#else
    auto &program_counter = context.Rip;
#endif
    for (int i = 0; i < 48 && program_counter; i++) {
        const DWORD64 pc = program_counter;

        HMODULE module = nullptr;
        char module_name[MAX_PATH] = "?";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCSTR>(pc), &module))
            GetModuleFileNameA(module, module_name, MAX_PATH);
        const char *module_short = strrchr(module_name, '\\');
        module_short = module_short ? module_short + 1 : module_name;
        const DWORD64 offset = pc - reinterpret_cast<DWORD64>(module);

        if (summary_frames && i < max_summary_frames)
            append_crash_frame(summary_frames, summary_frames_size, summary_len, i, module_short, offset);

        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = MAX_SYM_NAME;
        DWORD64 displacement = 0;
        IMAGEHLP_LINE64 line{ sizeof(IMAGEHLP_LINE64) };
        DWORD line_displacement = 0;
        if (stack_to_stderr) {
            const bool named = sym_ready && SymFromAddr(process, pc, &displacement, symbol);
            fprintf(stderr, "  #%02d %s+0x%llx %s+0x%llx\n", i, module_short, (unsigned long long)offset, named ? symbol->Name : "?", (unsigned long long)displacement);
            fflush(stderr);
        }
        if (sym_ready && SymFromAddr(process, pc, &displacement, symbol)) {
            if (SymGetLineFromAddr64(process, pc, &line_displacement, &line))
                LOG_CRITICAL("  #{:02} {}+{} {}+{} ({}:{})", i, module_short, log_hex(offset), symbol->Name, log_hex(displacement), line.FileName, line.LineNumber);
            else
                LOG_CRITICAL("  #{:02} {}+{} {}+{}", i, module_short, log_hex(offset), symbol->Name, log_hex(displacement));
        } else {
            LOG_CRITICAL("  #{:02} {}+{}", i, module_short, log_hex(offset));
        }

        DWORD64 image_base = 0;
        PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(pc, &image_base, nullptr);
        if (!function) {
#if defined(__aarch64__) || defined(_M_ARM64)
            // ARM64 leaf functions keep the return address in the link register.
            if (context.Lr == pc)
                break;
            program_counter = context.Lr;
#else
            // leaf function: the return address is on top of the stack
            program_counter = *reinterpret_cast<DWORD64 *>(context.Rsp);
            context.Rsp += 8;
#endif
        } else {
            void *handler_data = nullptr;
            DWORD64 establisher_frame = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, pc, function, &context, &handler_data, &establisher_frame, nullptr);
        }
    }
}

// Direct OS-level fallback when the async logger thread cannot drain (e.g. deadlock or
// crash on the logger thread itself).
static void append_crash_summary_fallback(const char *summary) noexcept {
    if (!summary || !summary[0] || !s_log_file_path[0])
        return;
    HANDLE h = CreateFileW(s_log_file_path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return;
    char buf[1024];
    const int n = std::snprintf(buf, sizeof(buf), "\n[crash] %s\n", summary);
    if (n > 0) {
        DWORD written = 0;
        WriteFile(h, buf, static_cast<DWORD>(n), &written, nullptr);
        FlushFileBuffers(h);
    }
    CloseHandle(h);
}

static void flush_or_fallback(const char *summary) noexcept {
    flush();
    if (auto tp = spdlog::thread_pool(); tp && tp->queue_size() > 0)
        append_crash_summary_fallback(summary);
}

static LONG WINAPI exception_handler(PEXCEPTION_POINTERS pExp) noexcept {
    const unsigned ec = pExp->ExceptionRecord->ExceptionCode;
    char reason[160]{};
    char top_frames[640]{};
    char summary[840]{};
    bool unwind_stack = false;
    switch (ec) {
    case EXCEPTION_ACCESS_VIOLATION: {
        LOG_CRITICAL("Exception EXCEPTION_ACCESS_VIOLATION ({}). ", log_hex(ec));
        const auto op = pExp->ExceptionRecord->ExceptionInformation[0];
        const auto addr = static_cast<unsigned long long>(pExp->ExceptionRecord->ExceptionInformation[1]);
        switch (op) {
        case 0:
            LOG_CRITICAL("Read violation at address {}.", log_hex(addr));
            std::snprintf(reason, sizeof(reason), "ACCESS_VIOLATION read 0x%llx", addr);
            break;
        case 1:
            LOG_CRITICAL("Write violation at address {}.", log_hex(addr));
            std::snprintf(reason, sizeof(reason), "ACCESS_VIOLATION write 0x%llx", addr);
            break;
        case 8:
            LOG_CRITICAL("DEP violation at address {}.", log_hex(addr));
            std::snprintf(reason, sizeof(reason), "ACCESS_VIOLATION dep 0x%llx", addr);
            break;
        default:
            std::snprintf(reason, sizeof(reason), "ACCESS_VIOLATION op=%llu 0x%llx", static_cast<unsigned long long>(op), addr);
            break;
        }
        unwind_stack = true;
        break;
    }
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
        LOG_CRITICAL("Exception EXCEPTION_ARRAY_BOUNDS_EXCEEDED ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "ARRAY_BOUNDS_EXCEEDED");
        unwind_stack = true;
        break;
    case EXCEPTION_DATATYPE_MISALIGNMENT:
        LOG_CRITICAL("Exception EXCEPTION_DATATYPE_MISALIGNMENT ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "DATATYPE_MISALIGNMENT");
        unwind_stack = true;
        break;
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
        LOG_CRITICAL("Exception EXCEPTION_FLT_DIVIDE_BY_ZERO ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "FLT_DIVIDE_BY_ZERO");
        unwind_stack = true;
        break;
    case EXCEPTION_ILLEGAL_INSTRUCTION:
        LOG_CRITICAL("Exception EXCEPTION_ILLEGAL_INSTRUCTION ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "ILLEGAL_INSTRUCTION");
        unwind_stack = true;
        break;
    case EXCEPTION_IN_PAGE_ERROR:
        LOG_CRITICAL("Exception EXCEPTION_IN_PAGE_ERROR ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "IN_PAGE_ERROR");
        unwind_stack = true;
        break;
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
        LOG_CRITICAL("Exception EXCEPTION_INT_DIVIDE_BY_ZERO ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "INT_DIVIDE_BY_ZERO");
        unwind_stack = true;
        break;
    case EXCEPTION_PRIV_INSTRUCTION:
        LOG_CRITICAL("Exception EXCEPTION_PRIV_INSTRUCTION ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "PRIV_INSTRUCTION");
        unwind_stack = true;
        break;
    case EXCEPTION_STACK_OVERFLOW:
        LOG_CRITICAL("Exception EXCEPTION_STACK_OVERFLOW ({}). ", log_hex(ec));
        std::snprintf(reason, sizeof(reason), "STACK_OVERFLOW");
        break;
    default:
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (unwind_stack)
        log_stack_trace(pExp->ContextRecord, top_frames, sizeof(top_frames), 16);
    format_crash_summary(summary, sizeof(summary), reason, top_frames);
    LOG_CRITICAL("{}", summary);
    flush_or_fallback(summary);
    return EXCEPTION_CONTINUE_SEARCH;
}

// abort() (failed asserts, std::terminate) logs the calling stack too
static void abort_handler(int) {
    CONTEXT context{};
    RtlCaptureContext(&context);
    LOG_CRITICAL("abort() called");
    fprintf(stderr, "abort() called\n");
    stack_to_stderr = true; // the asynchronous log may not get written before the process ends
    char top_frames[640]{};
    char summary[960]{};
    log_stack_trace(&context, top_frames, sizeof(top_frames), 16);
    const char *reason = s_terminate_reason[0] ? s_terminate_reason : "abort()";
    format_crash_summary(summary, sizeof(summary), reason, top_frames);
    LOG_CRITICAL("{}", summary);
    fprintf(stderr, "%s\n", summary);
    fflush(stderr);
    flush_or_fallback(summary);
}

void register_log_exception_handler() {
    if (!AddVectoredExceptionHandler(0, exception_handler)) {
        LOG_CRITICAL("Failed to register an exception handler");
    }
    signal(SIGABRT, abort_handler);
}

#else
void register_log_exception_handler() {}
#endif
} // namespace logging
