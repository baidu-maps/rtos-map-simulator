/**
 * Copyright (c) Baidu, Inc. 2026-2026. All rights reserved.
 * Description: 平台适配契约 —— 各平台须实现以下 C 接口，SDK 内部统一通过此契约调用。
 *
 * 新增平台步骤：
 *   1. 在平台工程中新建一个 .c/.cpp 文件，实现下列所有 bd_map_* 函数
 *   2. 在 src/adapter/build.mk 中添加平台路径，无需修改本文件
 */

#ifndef BD_MAP_PLATFORM_ADAPTER_H
#define BD_MAP_PLATFORM_ADAPTER_H

#ifdef __cplusplus
#include <cstddef>
extern "C" {
#else
#include <stddef.h>
#endif

/* ---------- 内存 ---------- */
void* bd_map_malloc(unsigned int size);
void* bd_map_realloc(void* ptr, unsigned int size);
void  bd_map_free(void* ptr);

/* ---------- 线程 ---------- */
unsigned int bd_map_get_current_task_id();

/* ---------- 日志 ---------- */
typedef enum {
    BD_LOG_NONE    = 0,
    BD_LOG_FATAL   = 1,
    BD_LOG_ERROR   = 2,
    BD_LOG_WARN    = 3,
    BD_LOG_INFO    = 4,
    BD_LOG_DEBUG   = 5,
    BD_LOG_VERBOSE = 6,
} BDLogLevel;

void bd_map_log(BDLogLevel level, const char* file, int line, const char* fmt, ...);

#ifdef __cplusplus
}
#endif

#endif // BD_MAP_PLATFORM_ADAPTER_H
