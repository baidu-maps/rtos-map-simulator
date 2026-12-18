//
//  navi_callback.h
//  Navi
//
//  Created by zhangbaojin on 2023/12/11.
//

#ifndef NAVI_CALLBACK_H
#define NAVI_CALLBACK_H

#include <functional>
#include <string>

#include "navi_type.h"

namespace baidu::rtos_map::navi
{
    /**
     * @brief 导航初始化回调
     * @param initSuccess 初始化成功或失败的标志
     */
    using NaviInitCallback = std::function<void(bool initSuccess)>;
    /**
     * @brief 导航更新路线回调
     * @param initSuccess 更新路线成功或失败的标志
     */
    using NaviUpdateRouteCallback = std::function<void(bool initSuccess)>;

    /**
     * @brief 导航诱导信息回调
     * @param naviType 导航类型
     * @param guideInfo 诱导信息
     */
    using NaviGuideInfoCallback = std::function<void(NaviType naviType, const std::string &guideInfo)>;

    /**
     * @brief 导航偏航回调
     * @param naviType 导航类型
     * @param yawingStatus 偏航状态
     */
    using NaviYawingCallback = std::function<void(NaviType naviType, NaviYawingStatus yawingStatus)>;

    /**
     * @brief 导航剩余里程回调
     * @param remainDistance 剩余里程（单位：米）
     */
    using NaviRemainDistanceCallback = std::function<void(NaviType naviType, int remainDistance)>;

    /**
     * @brief 导航剩余时间回调
     * @param remainTime 剩余时间（单位：秒）
     */
    using NaviRemainTimeCallback = std::function<void(NaviType naviType, int remainTime)>;

    /**
     * @brief 导航回调轨迹
     * @param naviType 导航类型
     * @param currentStepIndex 当前step索引
     * @param currentLocation 当前位置
     * @param nextPointOnStep step上的下一点
     * @param routeInfo 路线信息，可能为空
     */
    using NaviTrackCallback = std::function<void(NaviType naviType, int currentStepIndex, const std::string &currentLocation, const std::string &nextPointOnStep, const std::string &routeInfo)>;

    /**
     * @brief 导航到达目的地回调
     * @param naviType 导航类型
     */
    using NaviArriveDestCallback = std::function<void(NaviType naviType)>;

    /**
     * @brief 定位推进信息回调
     * @param naviType    导航类型
     * @param locDistance 累计 GPS 位移（单位：米，自上次 setRoute 起累计）
     * @param locSpeed    最近相邻两次定位之间的平均速度（单位：m/s）
     */
    using NaviLocationInfoCallback = std::function<void(NaviType naviType, double locDistance, float locSpeed)>;

    /**
     * @brief 巡航长连接状态回调
     * @param state   当前状态
     * @param code    原因；OK 表示正常变化
     * @param message 鉴权成功 / 失败时为服务端文案；断线时为错误码或关闭码的文字描述
     */
    using CruiseStateCallback = std::function<void(CruiseState state, CruiseErrorCode code,
                                                   const std::string& message)>;

}
#endif /* NAVI_CALLBACK_H */
