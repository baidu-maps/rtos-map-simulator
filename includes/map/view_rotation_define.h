#ifndef MAPSDK_VIEW_ROTATION_DEFINE_H
#define MAPSDK_VIEW_ROTATION_DEFINE_H

#include "rtos/v_type.h"
#include <string>

struct RotateEvent
{
    enum class Type {
        ROTATE_START,
        ROTATE_MOVE,
        ROTATE_END,
        UNKNOWN,
    };
    bool direction; // true: 顺时针，false: 逆时针
    float rotateDegree;
    float velocity;
    float duration;
    uint64_t timeStamp;
    Type type = Type::UNKNOWN;

    static const char* TypeToString(Type t) {
        switch (t) {
            case Type::ROTATE_START: return "rotatestart";
            case Type::ROTATE_MOVE: return "rotatemove";
            case Type::ROTATE_END: return "rotateend";
            default: return "unknown";
        }
    }

    static Type StringToType(const std::string &s) {
        if (s == "rotatestart") return Type::ROTATE_START;
        if (s == "rotatemove") return Type::ROTATE_MOVE;
        if (s == "rotateend") return Type::ROTATE_END;
        return Type::UNKNOWN;
    }
};

#endif
