#ifndef MAPSDK_VIEW_TOUCH_DEFINE_H
#define MAPSDK_VIEW_TOUCH_DEFINE_H

#include "rtos/v_type.h"
#include <string>
#include <vector>

namespace baidu::rtos_map::view {

struct Point {
    VFloat x;
    VFloat y;
};

struct Touch {
    int identifier;
    VFloat screenX;
    VFloat screenY;
    VFloat pageX;
    VFloat pageY;
    VFloat clientX;
    VFloat clientY;
    std::string targetId;
    uint64_t timeStamp;
};

struct TouchEvent {
    enum class Type {
        TOUCH_START,
        TOUCH_MOVE,
        TOUCH_END,
        TOUCH_CANCEL,
        UNKNOWN,
    };

    std::vector<Touch> touches;
    std::vector<Touch> changedTouches;
    std::vector<Touch> targetTouches;
    Type type = Type::UNKNOWN;
    size_t touchCount() const { return touches.size(); }

    static const char* TypeToString(Type t) {
        switch (t) {
            case Type::TOUCH_START: return "touchstart";
            case Type::TOUCH_MOVE: return "touchmove";
            case Type::TOUCH_END: return "touchend";
            case Type::TOUCH_CANCEL: return "touchcancel";
            default: return "unknown";
        }
    }

    static Type StringToType(const std::string &s) {
        if (s == "touchstart") return Type::TOUCH_START;
        if (s == "touchmove") return Type::TOUCH_MOVE;
        if (s == "touchend") return Type::TOUCH_END;
        if (s == "touchcancel") return Type::TOUCH_CANCEL;
        return Type::UNKNOWN;
    }
};

}

#endif
