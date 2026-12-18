#include "simulator_map_adapter.h"

#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <mutex>
#include <pthread.h>

namespace {

std::mutex g_log_mu;
FILE* g_log_file = nullptr;

const char* simulator_map_log_basename(const char* file) {
    if (!file || file[0] == '\0') {
        return "unknown";
    }
    const char* basename = file;
    for (const char* cursor = file; *cursor != '\0'; ++cursor) {
        if (*cursor == '/' || *cursor == '\\') {
            basename = cursor + 1;
        }
    }
    return basename[0] != '\0' ? basename : "unknown";
}

void simulator_map_format_time_ms(char* buf, size_t buflen) {
    using namespace std::chrono;
    const auto now = system_clock::now();
    const auto ms_part = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;
    const std::time_t sec = system_clock::to_time_t(now);
    std::tm local_tm{};
    localtime_r(&sec, &local_tm);
    std::snprintf(buf, buflen, "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                  local_tm.tm_year + 1900,
                  local_tm.tm_mon + 1,
                  local_tm.tm_mday,
                  local_tm.tm_hour,
                  local_tm.tm_min,
                  local_tm.tm_sec,
                  static_cast<int>(ms_part.count()));
}

void simulator_map_log_write_prefix(FILE* out, LogLevelDef level, const char* file, int line) {
    char time_buf[32];
    simulator_map_format_time_ms(time_buf, sizeof(time_buf));
    std::fprintf(out, "[SIM][%s][%d][%s:%d] ",
                 time_buf, (int)level, simulator_map_log_basename(file), line);
}

} // namespace

extern "C" {

void* simulator_map_malloc(unsigned int size) { return std::malloc(size); }
void* simulator_map_realloc(void* ptr, unsigned int size) { return std::realloc(ptr, size); }
void simulator_map_free(void* ptr) { std::free(ptr); }

unsigned int simulator_map_get_current_task_id() {
    return static_cast<unsigned int>(reinterpret_cast<uintptr_t>(pthread_self()) & 0xffffffffU);
}

void* simulator_map_cjson_malloc(unsigned int size) { return std::malloc(size); }
void simulator_map_cjson_free(void* ptr) { std::free(ptr); }

void simulator_map_log(LogLevelDef level, const char* file, int line, const char* fmt, ...) {
    if (level > LogLevelDef::LV_DEBUG) return;
    std::lock_guard<std::mutex> lock(g_log_mu);
    simulator_map_log_write_prefix(stderr, level, file, line);
    va_list args;
    va_start(args, fmt);
    std::vfprintf(stderr, fmt, args);
    va_end(args);
    std::fprintf(stderr, "\n");
    if (g_log_file) {
        simulator_map_log_write_prefix(g_log_file, level, file, line);
        va_list args2;
        va_start(args2, fmt);
        std::vfprintf(g_log_file, fmt, args2);
        va_end(args2);
        std::fprintf(g_log_file, "\n");
        std::fflush(g_log_file);
    }
}

void simulator_map_debug(LogLevelDef level, const char* file, int line, const char* fmt, ...) {
    std::lock_guard<std::mutex> lock(g_log_mu);
    simulator_map_log_write_prefix(stdout, level, file, line);
    va_list args;
    va_start(args, fmt);
    std::vfprintf(stdout, fmt, args);
    va_end(args);
    std::fprintf(stdout, "\n");
    if (g_log_file) {
        simulator_map_log_write_prefix(g_log_file, level, file, line);
        va_list args2;
        va_start(args2, fmt);
        std::vfprintf(g_log_file, fmt, args2);
        va_end(args2);
        std::fprintf(g_log_file, "\n");
        std::fflush(g_log_file);
    }
}

void SetSimulatorLogFile(FILE* f) {
    std::lock_guard<std::mutex> lock(g_log_mu);
    g_log_file = f;
}

long long simulator_map_getticks() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
}

long long simulator_map_timestamps() {
    auto now = std::chrono::system_clock::now().time_since_epoch();
    return static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
}

}
