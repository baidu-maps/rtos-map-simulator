#ifndef LAYER_TYPE_DEFINE_H
#define LAYER_TYPE_DEFINE_H
#include "../../../base/v_point.h"
#include <functional>
#include <string>
namespace baidu::rtos_map::view {
    // 枚举值随库发布固定，不随 ENABLE_MVT/ENABLE_BVT 编译宏变化，保证跨库调用稳定
    enum class LayerType {
        BDTILELAYER = 0,
        WEBMERCATOR_TILELAYER,
        OVERLAYER,
        LOCATIONLAYER,
        SNAP_LAYER,
        MVT_LAYER,
        BVT_LAYER,
        SCALE_CONTROL_LAYER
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
        VDouble gestureValue = 0;   // 旋转手势事件为 RotateEvent::rotateAngle（弧度，非负）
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

    // 默认定位图层与定位 marker 的 id（getLocationLayerHandles 返回）。id 在 Destroy(h) 前一直有效。
    // 应用只用于自定义样式：setMarkerIcon/setMarkerVImage/setMarkerSize/setMarkerOffset 改 markerId，
    // 改完调用 updateLayer(h, layerId) 生效；显隐用 showLocationLayer。位置和角度由 SDK 按定位/罗盘维护，
    // setMarkerPosition/setMarkerAngle 会被下一次回调覆盖；不应据此 destroyOverlay/destroyLayer。
    struct LocationLayerHandles {
        int layerId = -1;
        int markerId = -1;
    };
}

#endif
