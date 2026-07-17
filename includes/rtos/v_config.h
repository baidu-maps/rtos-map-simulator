/**
 * platform specific options
 */

#ifndef MAPSDK_BASE_RTOS_VCONFIG_H
#define MAPSDK_BASE_RTOS_VCONFIG_H

/**
 * 预编译宏定义，定义虚拟平台的挂接的真实平台
 */
// 定义RTOS平台全局宏
#define __V_RTOS_PLATFORM__

/************************************************************************/
/* 引擎只支持Unicode工程                                                    */
/************************************************************************/
#ifndef _UNICODE
#define _UNICODE
#endif // _UNICODE
#ifndef UNICODE
#define UNICODE
#endif // UNICODE

#endif // MAPSDK_BASE_RTOS_VCONFIG_H
