#pragma once

#include <string>

namespace simulator {

enum class WatchShape {
    CIRCLE,    // 圆形表盘
    RECTANGLE  // 方形表盘
};

struct WatchStyle {
    WatchShape shape{WatchShape::CIRCLE};
    int width{466};
    int height{466};

    // 默认圆形表盘
    static WatchStyle Circle(int size = 466) {
        return WatchStyle{WatchShape::CIRCLE, size, size};
    }

    // 方形表盘
    static WatchStyle Rectangle(int w, int h) {
        return WatchStyle{WatchShape::RECTANGLE, w, h};
    }

    // 正方形表盘
    static WatchStyle Square(int size) {
        return WatchStyle{WatchShape::RECTANGLE, size, size};
    }

    // 是否需要绘制视口蒙版（圆形表盘绘制四角扇形，方形表盘绘制圆角矩形）
    bool needsViewportMask() const {
#ifdef DISABLE_WATCH_VIEWPORT_MASK
        return false;
#else
        return true;
#endif
    }

    std::string toString() const {
        if (shape == WatchShape::CIRCLE) {
            return "Circle(" + std::to_string(width) + ")";
        }
        return "Rect(" + std::to_string(width) + "x" + std::to_string(height) + ")";
    }
};

} // namespace simulator