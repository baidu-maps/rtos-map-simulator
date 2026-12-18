#pragma once

#include "watch_style.h"

// 替换为实际的百度地图 AK 和包名，或通过编译选项 -DMAPSDK_AK="..." 注入
#ifndef MAPSDK_AK
#define MAPSDK_AK "your_ak"
#endif

// 控制地图左上角是否显示 "demo 名 + demo ok: xxx" 状态文本，编译选项 -DSHOW_DEMO_STATUS_TEXT=0 可关闭
#ifndef SHOW_DEMO_STATUS_TEXT
#define SHOW_DEMO_STATUS_TEXT 0
#endif

#ifndef MAPSDK_PACKAGE_NAME
#define MAPSDK_PACKAGE_NAME "your_package_name"
#endif

namespace simulator {

inline WatchStyle GetWatchStyle() {
    static WatchStyle style = WatchStyle::Circle(466);
    // static WatchStyle style = WatchStyle::Rectangle(466, 665);
    return style;
}

inline int GetMapWidth() {
    return GetWatchStyle().width;
}

inline int GetMapHeight() {
    return GetWatchStyle().height;
}

} // namespace simulator
