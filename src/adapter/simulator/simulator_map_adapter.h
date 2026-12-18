
#ifndef _SIMULATOR_MAP_ADAPTER_H_
#define _SIMULATOR_MAP_ADAPTER_H_

#ifdef __cplusplus
extern "C" {
#endif

// 通用内存申请、释放
void* simulator_map_malloc(unsigned int size);
// ptr为空相当于新申请内存，size为0相当于释放ptr内存
void* simulator_map_realloc(void* ptr, unsigned int size);
void simulator_map_free(void *ptr);

unsigned int simulator_map_get_current_task_id();

// cjson内存申请、释放
void* simulator_map_cjson_malloc(unsigned int size);
void simulator_map_cjson_free(void *ptr);

typedef enum {
    LV_NONE = 0x00,
    LV_FATAL = 0x01,
    LV_ERROR = 0x02,
    LV_WARN = 0x03,
    LV_INFO = 0x04,
    LV_DEBUG = 0x05,
    LV_MAX
} LogLevelDef;

// 定义日志宏入口
#define SIMULATOR_MAP_LOG(level, fmt, ...) \
    simulator_map_log(level, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#define SIMULATOR_MAP_DEBUG(level, fmt, ...) \
    simulator_map_debug(level, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

// 日志
void simulator_map_log(LogLevelDef level, const char *file, int line, const char *fmt, ...);

void simulator_map_debug(LogLevelDef level, const char *file, int line, const char *fmt, ...);

// 时间
long long simulator_map_getticks(); // 开机以来的毫秒数（64-bit）
long long simulator_map_timestamps(); // Unix 毫秒级时间戳（64-bit）

#ifdef __cplusplus
}
#endif
#endif//_SIMULATOR_MAP_ADAPTER_H_
