//
//  traffic_light_type.h
//  Lamp
//
//  红绿灯对外类型（经 navi/navi_api.h 公开）。坐标均为 inputCoordType（x=经度，y=纬度）。
//

#ifndef MAPSDK_LAMP_TRAFFIC_LIGHT_TYPE_H
#define MAPSDK_LAMP_TRAFFIC_LIGHT_TYPE_H

#include <cstdint>
#include <functional>
#include <vector>
#include "../base/v_point.h"

namespace baidu::rtos_map::lamp {

    enum class LampColor {
        UNKNOWN = -1,
        OFF = 11,
        RED = 21,
        YELLOW = 22,
        GREEN = 23,
        YELLOW_FLASH = 24
    };

    // 下一个命中的红绿灯：只在有路线导航时推送，每秒一次，最多 1 个
    struct NextTrafficLight {
        int distance = -1;              // 沿路线到路口的剩余米数；偏航时退化为自由距离；-1 表示未知
        LampColor color = LampColor::UNKNOWN;
        int remainSeconds = -1;         // -1 表示没有倒计时
        VDPOINT location;               // 路口坐标，inputCoordType
        int flowDirection = 0;          // 路线方向灯的 road_flow_direction：11 直行 12 左转 13 右转 ...
    };

    using TrafficLightCallback = std::function<void(const std::vector<NextTrafficLight>& lights)>;

    struct LampViewOption {
        // 图标缩放，必须大于 0：气泡（背景、方向灯、数字或文案）尺寸 = 源图像素 × scale；
        // 灯标尺寸 = 48×58 × scale，但不小于 40×48（scale 约 0.83 以下灯标都是 40×48）
        float scale = 0.5f;
        // false：只画路口灯标，不画倒计时气泡，倒计时由应用用灯态回调自己画。巡航时始终不画气泡
        bool showBubble = true;
    };
}

#endif // MAPSDK_LAMP_TRAFFIC_LIGHT_TYPE_H
