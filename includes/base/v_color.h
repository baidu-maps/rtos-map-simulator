/**
 * definitions / functions for VColor structure
 */
#ifndef MAPSDK_BASE_VCOLOR_H
#define MAPSDK_BASE_VCOLOR_H

#include "rtos/v_type.h"
#include <string>

namespace baidu::rtos_map {

class VColor {
public:
    VByte r;
    VByte g;
    VByte b;
    VByte a;

    VColor(VByte r = 0, VByte g = 0, VByte b = 0, VByte a = 255)
        : r(r), g(g), b(b), a(a) {}

    static VColor fromHex(const std::string& hex);

    void setAlpha(float alpha);

    std::string toHex() const;

    std::string toRGBAString() const;

    VColor& operator=(uint32_t color);

    uint32_t toUint32() const;
};

} // namespace baidu::rtos_map

#endif
