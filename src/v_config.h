/**
 * map sdk related options
 */

#ifndef MAPSDK_BASE_VCONFIG_H
#define MAPSDK_BASE_VCONFIG_H

// 原 SDK 内部 src/base/rtos/v_config.h 只提供以下平台宏，模拟器侧内联，避免暴露 SDK 内部头
#define __V_RTOS_PLATFORM__
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef UNICODE
#define UNICODE
#endif

#define _VBO_SIZE_CHECK_ // VBO check

// 离线包网络异常测试宏
#define __V_OFFMAPERROR__

// 资源自适应宏
#define __V_RES_ADAPTER__ 1

// 是否开启数据加密
// #define __MAP_DATA_ENCRYPT__

/** VOS路径最大长度 */
#define VI_MAX_PATH_LEN 512

// 定义性能日志宏
#define __SOCKET_OPTIMIZATION__
// #define SOCKET_DEBUG

// 定义日志输出的文件路径
#define LOG_FILE_PATH "/sdcard/text.txt"

// #define MAP_ROOT_DIR "/sdcard/internal/com.baidu.BaiduMap/cache"
// 资源根目录：用于离线/缓存数据读取。
// Windows 下要求目录尽量与 exe 相对（模拟设备目录本地化），否则会继续读取 macOS 的绝对路径导致样式/瓦片读取失败。
#ifdef _WIN32
#define ROOT_DIR "app/bd_map"
#else
#define ROOT_DIR "app/bd_map"
#endif

// #define MAP_ROOT_DIR "user/bd_map"

// 地图license文件存放路径
// #define MAP_LICENSE_DIR "/sdcard/BaiduMap/license"

#define TEST_FILE_PATH "/sdcard/BaiduMap/test_file.txt"

// 地图数据文件存放路径
#define MAP_NAVIGATION_NAME "path.data"
#define MAP_ROUTES_DATA_1 "routes_1.data"
#define MAP_ROUTES_DATA_2 "routes_2.data"
#define MAP_ROUTES_DATA_3 "routes_3.data"
#define MAP_GUIDEBOOK_DATA "guidebook_route.data"
#define MAP_ROUTES_GEOJSON_1 "routes_1.geojson"
#define MAP_ROUTES_GEOJSON_2 "routes_2.geojson"
#define MAP_ROUTES_GEOJSON_3 "routes_3.geojson"
#define MAP_GUIDEBOOK_GEOJSON "guidebook_route.geojson"
/************************************************************************/

#ifdef ENABLE_BVT
// BVT用到的资源文件
// #define BVT_MAP_RES_IMG_DIR MAP_ROOT_DIR "/MapRes"
// #define BVT_MAP_RES_INIT_PATH MAP_ROOT_DIR  "/MapRes/init.png"
// #define BVT_MAP_STYLE_FILE MAP_ROOT_DIR "/CommonTheme.sty"

#endif

// LOG LEVELS
#define CURRENT_LOG_LEVEL LOG_LEVEL::DEBUG
#define CURRENT_FILE_LOG_LEVEL LOG_LEVEL::INFO

// enable one of them
#define MAP_FORMAT_SVG 1
#define MAP_FORMAT_SVG_REDUCE_ELEMENT 0
#define MAP_FORMAT_PNG 1
#define MAP_FORMAT_PNG_CUSTOMIZE 0

#if MAP_FORMAT_PNG
// 原瓦片是否放大2倍：256*256————>512*512
#define DISPLAY_LARGE_TILE 1
#else
#define DISPLAY_LARGE_TILE 0
#endif
#endif // MAPSDK_BASE_VCONFIG_H
