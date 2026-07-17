#ifndef BD_MAP_ADAPTER_H
#define BD_MAP_ADAPTER_H

#ifdef __cplusplus
#include <cstddef>
#include <cstdlib>
#include <new>
#else
#include <stddef.h>
#include <stdlib.h>
#endif

/* ---------- 平台底层头文件 ---------- */
#ifdef HONOR_PLATFORM
#include "honor_map_adapter.h"
#elif defined(OPPO_PLATFORM)
#include "oppo_system.h"
#elif defined(HUAWEI_PLATFORM)
#include "huawei_log.h"
#elif defined(RTOS_SIMULATOR)
#include "simulator_map_adapter.h"
#endif

/* ---------- 内存分配宏（与 v_memory.h 历史约定一致） ---------- */
#ifdef HONOR_PLATFORM
#define V_malloc(size) honor_map_malloc((unsigned int)(size))
#define V_free(ptr) honor_map_free(ptr)
#define V_realloc(ptr, size) honor_map_realloc((ptr), (unsigned int)(size))
#define V_cjson_malloc(size) honor_map_cjson_malloc((unsigned int)(size))
#define V_cjson_free(ptr) honor_map_cjson_free(ptr)
#define V_get_current_task_id() honor_map_get_current_task_id()
#elif defined(OPPO_PLATFORM)
#define V_malloc(size) BMap_Platform_Malloc((unsigned int)(size))
#define V_free(ptr) BMap_Platform_Free(ptr)
#define V_realloc(ptr, size) realloc((ptr), (size))
#define V_cjson_malloc(size) V_malloc(size)
#define V_cjson_free(ptr) V_free(ptr)
#define V_get_current_task_id() 0
#elif defined(HUAWEI_PLATFORM)
#define V_malloc(size) malloc(size)
#define V_free(ptr) free(ptr)
#define V_realloc(ptr, size) realloc((ptr), (size))
#define V_cjson_malloc(size) ::operator new(size, std::nothrow)
#define V_cjson_free(ptr) ::operator delete(ptr)
#define V_get_current_task_id() 0
#elif defined(RTOS_SIMULATOR)
#define V_malloc(size) simulator_map_malloc((unsigned int)(size))
#define V_free(ptr) simulator_map_free(ptr)
#define V_realloc(ptr, size) simulator_map_realloc((ptr), (unsigned int)(size))
#define V_cjson_malloc(size) simulator_map_cjson_malloc((unsigned int)(size))
#define V_cjson_free(ptr) simulator_map_cjson_free(ptr)
#define V_get_current_task_id() simulator_map_get_current_task_id()
#else
#define V_malloc(size) malloc(size)
#define V_free(ptr) free(ptr)
#define V_realloc(ptr, size) realloc((ptr), (size))
#define V_cjson_malloc(size) malloc(size)
#define V_cjson_free(ptr) free(ptr)
#define V_get_current_task_id() 0
#endif

#ifdef __cplusplus

class BDMapHeapBase {
public:
    void* operator new(size_t size) {
        return V_malloc(size);
    }

    void operator delete(void* p) {
        V_free(p);
    }

    void* operator new[](size_t size) {
        return V_malloc(size);
    }

    void operator delete[](void* p) {
        V_free(p);
    }
};

#endif

#endif // BD_MAP_ADAPTER_H
