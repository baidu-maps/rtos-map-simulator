#ifndef LAYER_TYPE_DEFINE_H
#define LAYER_TYPE_DEFINE_H
#include "../../../base/v_point.h"
#include <functional>
#include <string>
// #define ENABLE_BVT
namespace baidu::rtos_map::view {
    enum class LayerType {
        BDTILELAYER = 0,
        WEBMERCATOR_TILELAYER,
        OVERLAYER,
        LOCATIONLAYER,
        SNAP_LAYER,
#ifdef ENABLE_MVT
        MVT_LAYER
#endif
#ifdef ENABLE_BVT
        BVT_LAYER
#endif
    };

    // 图层事件类型
    enum class LayerEventType {
        // 触摸事件
        TOUCH_DOWN,
        TOUCH_MOVE,
        TOUCH_UP,
        TOUCH_CANCEL,

        // 点击/长按
        CLICK,
        LONG_PRESS,

        // 手势事件
        ROTATION_START,
        ROTATION,
        ROTATION_END,

        PINCH_START,
        PINCH,
        PINCH_END,
    };

    // 通用事件信息
    struct LayerEventInfo {
        LayerEventType eventType;
        VDPOINT screenPos;  
        VDPOINT mercatorPos;
        VDouble gestureValue = 0;
        uint64_t timestamp = 0;
        void* userData = nullptr;
    };

    // 事件回调
    using LayerEventCallback = std::function<void(const LayerEventInfo&)>;
    using LayerEventCallbackHandle = int;
    struct LayerEventCallbackEntry {
        LayerEventCallbackHandle handle;
        LayerEventCallback callback;
    };
}

#endif
