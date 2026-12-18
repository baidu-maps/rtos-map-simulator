/**
 * Copyright (c) Baidu, Inc. 2026-2026. All rights reserved.
 * Description: Simulator 应用侧 bd_map_* 契约实现。
 *   将 platform_adapter.h 要求的 bd_map_* 函数转发到 simulator_map_* 接口。
 *   simulator_map_* 由本仓库 posix/win 后端提供。
 */

#include "simulator_map_adapter.h"
#include "platform_adapter.h"

#include <stdarg.h>
#include <stdio.h>

void* bd_map_malloc(unsigned int size) {
    return simulator_map_malloc(size);
}

void* bd_map_realloc(void* ptr, unsigned int size) {
    return simulator_map_realloc(ptr, size);
}

void bd_map_free(void* ptr) {
    simulator_map_free(ptr);
}

unsigned int bd_map_get_current_task_id() {
    return simulator_map_get_current_task_id();
}

void bd_map_log(BDLogLevel level, const char* file, int line, const char* fmt, ...) {
    char buf[2048];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    simulator_map_log((LogLevelDef)level, file, line, "%s", buf);
}
