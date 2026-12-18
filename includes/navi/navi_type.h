//
//  navi_type.h
//  Navi
//
//  Created by zhangbaojin on 2023/12/11.
//

#ifndef NAVi_TYPE_H
#define NAVi_TYPE_H

namespace baidu::rtos_map::navi
{
    /**
     * @enum NaviType
     * @brief 导航类型枚举
     */
    enum class NaviType
    {
        /**
         * @brief 未知类型
         */
        UNKNOWN = -1,
        /**
         * @brief 步行
         */
        WALKING = 0,
        /**
         * @brief 骑行
         */
        BIKING,
        /**
         * @brief 摩托车（诱导文案与骑行相同；FOLLOW 时地图按当前绑路线段方向旋转）
         */
        MOTOBIKE,
        /**
         * @brief 模拟
         */
        MOCKING = 100
    };

    /**
     * @enum NaviStatus
     * @brief 导航状态
     */
    enum class NaviStatus
    {
        /**
         * @brief 未知状态
         */
        UNKNOWN = -1,
        /**
         * @brief 导航运行中
         */
        NAVI_RUNNING,
        /**
         * @brief 导航暂停
         */
        NAVI_PAUSED
    };

    /**
     * @enum NaviYawingStatus
     * @brief 导航偏航状态
     */
    enum class NaviYawingStatus
    {
        /**
         * @brief 导航状态正常，没有偏航
         */
        NORMAL = 0,
        /**
         * @brief 正在偏航
         */
        YAWING,
        /**
         * @brief 偏航失败或者偏航过程中主动取消偏航，达到重新偏航状态
         */
        YAWING_FAILED_OR_CANCELLED,
        /**
         * @brief 重新规划成功
         */
        REPLAN_SUCCESS
    };

    enum class NavViewMode {
        NORMAL,
        FOLLOW,
        OVERVIEW,
        FREE
    };

    // 导航覆盖物 id（InitNaviView 返回）。id 仅在 InitNaviView 到 ExitNavi / StopCruise 间有效，
    // 应用只应用其自定义样式（MapViewApi），不应据此销毁覆盖物。
    // layerId 是路线与起终点所在图层（改路线样式后可 updateLayer）；车标在 SDK 内部的独立图层（位于红绿灯之上），
    // 由 SDK 在定位、罗盘更新和视图切换时刷新，改车标样式后不需要 updateLayer。巡航没有路线，layerId 为 -1。
    struct NaviOverlayHandles {
        int layerId = -1;
        int locationMarkerId = -1;
        int startMarkerId = -1;
        int endMarkerId = -1;
        int polylineId = -1;
    };

    // 无路线巡航的长连接状态（NaviApi::RegisterCruiseStateCallback）。AUTHING 对外归入 CONNECTING；
    // 断开后直到再次 RUNNING 之前一直报 RECONNECTING
    enum class CruiseState { IDLE, CONNECTING, RUNNING, RECONNECTING, FAILED };

    enum class CruiseErrorCode {
        OK = 0,
        NETWORK,            // 建连失败、断线
        HANDSHAKE,          // WebSocket 握手失败
        AUTH_TIMEOUT,       // 10 s 内没有鉴权应答
        AUTH_FAILED,        // 鉴权 status 非 0，或巡航 ak / 设备 ID / 坐标系不满足（未建连）；不重试
        LICENSE_INVALID     // 预留：运行期间 license 失效
    };
}

#endif /* NAVi_TYPE_H */
