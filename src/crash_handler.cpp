#include "crash_handler.h"

#if defined(MAPAPP_DEBUG_CRASH_HANDLER) && defined(_WIN32)

// Windows 下使用 SEH + DbgHelp + SIGABRT + std::set_terminate 打印崩溃栈。
// SetUnhandledExceptionFilter  : 捕获访问违规、段错误等 SEH 异常
// signal(SIGABRT)              : 捕获 abort() / assert() 触发（exit code 3）
// std::set_terminate           : 捕获未捕获 C++ 异常、std::terminate()
//
// 输出策略：
//   1. WriteFile(STD_ERROR_HANDLE) — 绕过 stdio 缓冲，管道断裂时仍能写出
//   2. 同步写入 crash_<pid>.log — 进程终止后仍可查阅
#include <cstdio>
#include <cstdlib>
#include <csignal>
#include <exception>
#include <windows.h>
#include <dbghelp.h>

namespace {

HANDLE g_sym_process = nullptr;
HANDLE g_crash_log   = INVALID_HANDLE_VALUE;

// 向 stderr 句柄 + crash log 同时写一行（无缓冲）
void crash_write(const char* s) {
    DWORD written = 0;
    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
    DWORD  len  = static_cast<DWORD>(strlen(s));
    if (hErr != INVALID_HANDLE_VALUE) WriteFile(hErr, s, len, &written, nullptr);
    if (g_crash_log != INVALID_HANDLE_VALUE) WriteFile(g_crash_log, s, len, &written, nullptr);
}

void print_backtrace(const char* reason) {
    char line[512];

    std::snprintf(line, sizeof(line), "\n[mapapp_demo][CRASH] %s\n", reason);
    crash_write(line);

    HANDLE process = g_sym_process ? g_sym_process : GetCurrentProcess();

    void* frames[128];
    USHORT count = CaptureStackBackTrace(0, 128, frames, nullptr);

    char symBuf[sizeof(SYMBOL_INFO) + 256] = {0};
    SYMBOL_INFO* sym = reinterpret_cast<SYMBOL_INFO*>(symBuf);
    sym->MaxNameLen   = 255;
    sym->SizeOfStruct = sizeof(SYMBOL_INFO);

    IMAGEHLP_LINE64 lineInfo{};
    lineInfo.SizeOfStruct = sizeof(IMAGEHLP_LINE64);

    for (USHORT i = 0; i < count; ++i) {
        DWORD64 addr = reinterpret_cast<DWORD64>(frames[i]);
        DWORD   disp = 0;
        if (SymFromAddr(process, addr, nullptr, sym)) {
            if (SymGetLineFromAddr64(process, addr, &disp, &lineInfo)) {
                std::snprintf(line, sizeof(line), "  #%-3u %-60s  %s:%lu\n",
                              i, sym->Name, lineInfo.FileName, lineInfo.LineNumber);
            } else {
                std::snprintf(line, sizeof(line), "  #%-3u %-60s  [0x%llx]\n",
                              i, sym->Name, static_cast<unsigned long long>(addr));
            }
        } else {
            std::snprintf(line, sizeof(line), "  #%-3u 0x%llx\n",
                          i, static_cast<unsigned long long>(addr));
        }
        crash_write(line);
    }
    crash_write("[mapapp_demo][CRASH] end backtrace\n");
}

LONG WINAPI crash_exception_handler(EXCEPTION_POINTERS* info) {
    char reason[64];
    std::snprintf(reason, sizeof(reason), "unhandled SEH exception 0x%08lx",
                  info ? info->ExceptionRecord->ExceptionCode : 0u);
    print_backtrace(reason);
    return EXCEPTION_EXECUTE_HANDLER;
}

void abort_signal_handler(int /*sig*/) {
    print_backtrace("abort() / assert() called (SIGABRT)");
    signal(SIGABRT, SIG_DFL);
    raise(SIGABRT);
}

void on_terminate() {
    std::exception_ptr ep = std::current_exception();
    if (ep) {
        try {
            std::rethrow_exception(ep);
        } catch (const std::exception& e) {
            char reason[256];
            std::snprintf(reason, sizeof(reason),
                          "std::terminate() - uncaught exception: %s", e.what());
            print_backtrace(reason);
        } catch (...) {
            print_backtrace("std::terminate() - uncaught unknown exception");
        }
    } else {
        print_backtrace("std::terminate() called (no active exception)");
    }
    std::abort();
}

}  // namespace

void InitCrashHandler() {
#if defined(_MSC_VER)
    // 抑制 Windows "程序停止工作" 对话框，保证 CI/脚本环境下不弹窗（MSVC CRT 扩展）
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif

    // 在 exe 同目录创建 crash_<pid>.log，保证即使 pipe 断裂也能获取堆栈
    {
        wchar_t exePath[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        // 找最后一个 \ 截断得到目录
        wchar_t* last = wcsrchr(exePath, L'\\');
        if (last) *(last + 1) = L'\0';

        wchar_t logPath[MAX_PATH] = {};
        swprintf(logPath, MAX_PATH, L"%scrash_%lu.log", exePath, GetCurrentProcessId());
        g_crash_log = CreateFileW(logPath, GENERIC_WRITE, FILE_SHARE_READ,
                                  nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    }

    // 提前加载符号，避免在崩溃上下文中加载失败
    g_sym_process = GetCurrentProcess();
    SymInitialize(g_sym_process, nullptr, TRUE);

    SetUnhandledExceptionFilter(crash_exception_handler);
    signal(SIGABRT, abort_signal_handler);
    std::set_terminate(on_terminate);
}

#elif defined(MAPAPP_DEBUG_CRASH_HANDLER)

#include <csignal>
#include <cstdlib>
#include <execinfo.h>
#include <unistd.h>

namespace {

volatile sig_atomic_t g_crash_handling = 0;

void crash_signal_handler(int sig) {
    if (g_crash_handling != 0) {
        _exit(128 + sig);
    }
    g_crash_handling = 1;

    static const char kHeader[] = "\n[mapapp_demo][CRASH] signal caught, backtrace:\n";
    (void)write(STDERR_FILENO, kHeader, sizeof(kHeader) - 1);

    void* frames[128];
    const int count = backtrace(frames, static_cast<int>(sizeof(frames) / sizeof(frames[0])));
    if (count > 0) {
        backtrace_symbols_fd(frames, count, STDERR_FILENO);
    }

    static const char kFooter[] = "[mapapp_demo][CRASH] end backtrace\n";
    (void)write(STDERR_FILENO, kFooter, sizeof(kFooter) - 1);

    signal(sig, SIG_DFL);
    raise(sig);
}

}  // namespace

void InitCrashHandler() {
    signal(SIGABRT, crash_signal_handler);
    signal(SIGSEGV, crash_signal_handler);
    signal(SIGBUS, crash_signal_handler);
    signal(SIGILL, crash_signal_handler);
    signal(SIGFPE, crash_signal_handler);
}

#else

void InitCrashHandler() {
}

#endif
