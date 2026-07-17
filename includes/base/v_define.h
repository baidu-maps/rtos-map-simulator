/**
 * generic definitions for project
 */

#ifndef MAPSDK_BASE_VDEFINE_H
#define MAPSDK_BASE_VDEFINE_H

#include "v_config.h"

/**
 * 包含相应平台的数据类型定义
 */
#include "rtos/v_define.h"

#ifdef BUILD_MAP_CONFIG
#include BUILD_MAP_CONFIG
#else
// #include "../build_map_default.h"
#endif

#ifndef _DEBUG
#define _DEBUG
#endif
// 定义诊断宏
#ifdef _DEBUG
#define _CVLOG_DEBUG // 定义cvlog的Debug宏
#endif


#ifndef GEO_LOCATION
// #define GEO_LOCATION
#endif

#ifndef ENABLE_BVT

#ifndef TEST_OVER_LAYER
#define TEST_OVER_LAYER
#endif

// 检索功能模块
#ifndef SEARCH_FEATURE_MODULE
#define SEARCH_FEATURE_MODULE
#endif
#endif

// 地图功能模块
#ifndef MAPVIEW_COMPONENT_MODULE
#define MAPVIEW_COMPONENT_MODULE
#endif

// 地图上层接口模块
#ifndef MAP_FEATURE_MODULE
#define MAP_FEATURE_MODULE
#endif

// 鉴权功能模块
#ifndef AUTHENTICATE_FEATURE_MODULE
#define AUTHENTICATE_FEATURE_MODULE
#endif

// license校验功能模块
#ifndef LICENSE_FEATURE_MODULE
#define LICENSE_FEATURE_MODULE
#endif

// version模块
#ifndef SDK_BASE_FEATURE_MODULE
#define SDK_BASE_FEATURE_MODULE
#endif

#ifndef MAP_COMPASS_MODULE
#define MAP_COMPASS_MODULE
#endif

#ifndef MAP_GEO_MODULE
#define MAP_GEO_MODULE
#endif

// Navi导航功能模块
#ifndef NAVI_FEATURE_MODULE
#define NAVI_FEATURE_MODULE
#endif

#define VPRINTF_LOG

#endif // MAPSDK_BASE_VDEFINE_H
