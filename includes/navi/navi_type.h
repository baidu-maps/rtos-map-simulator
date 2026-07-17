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
}

#endif /* NAVi_TYPE_H */
