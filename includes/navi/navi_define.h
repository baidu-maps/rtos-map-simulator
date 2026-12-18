//
//  navi_define.h
//  Navi
//
//  Created by zhangbaojin on 2023/12/13.
//

#ifndef NAVI_DEFINE_H
#define NAVI_DEFINE_H

// 定义导航组件debug日志宏
// #define __RTOS_NAVI_DEBUG_LOG__

// 定义导航组件控制异常输出的宏
#define __RTOS_NAVI_EXCEPTION_OUTPUT__

// 定义导航组件头文件引入的宏
#define __RTOS_PLATFORM_NAVI__

// 定义导航组件使用简化数据的宏
#define __RTOS_NAVI_USE_SIMPLIFY_DATA__

// 定义导航可视化是否启用的宏（1 启用，0 禁用）
// 如果地图组件尚未初始化或希望禁用可视化展示，可将此宏设为 0，导航将只做本地计算，不创建 overlay/marker/polyline
#ifndef __RTOS_NAVI_VISUALIZATION_ENABLED__
#define __RTOS_NAVI_VISUALIZATION_ENABLED__ 1
#endif

#endif /* NAVI_DEFINE_H */
