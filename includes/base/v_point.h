/**
 * definitions / functions for various Point structure
 */
#ifndef MAPSDK_BASE_VPOINT_H
#define MAPSDK_BASE_VPOINT_H

#include <cmath>
#include <string>
#include "rtos/v_type.h"
#define V_RADIX_POINT 100

namespace baidu::rtos_map {
    const double DEPSILON = 1e-10; 
    typedef struct _VDPoint
    {
        VDouble x; // X 轴坐标
        VDouble y; // Y 轴坐标
        _VDPoint() : x(0.0), y(0.0) {}
        _VDPoint(VDouble dx, VDouble dy) : x(dx), y(dy) {}
        bool operator==(_VDPoint const &rhs) const
        {
            return std::fabs(x - rhs.x) < DEPSILON && std::fabs(y - rhs.y) < DEPSILON;
        }
        bool operator!=(_VDPoint const &rhs) const
        {
            return !(*this == rhs);
        }
        bool to_jsonstr(std::string &str) const
        {
            str = "{\"x\": " + std::to_string(x) + ", \"y\": " + std::to_string(y) + "}";
            return true;
        }
    } VDPOINT, *LPVDPOINT;

    typedef struct _VPoint3
    {
        VLong x; // X 轴坐标
        VLong y; // Y 轴坐标
        VLong z; // Z 轴坐标
    public:
        _VPoint3() : x(0), y(0), z(0) {}
        _VPoint3(VLong xNew, VLong yNew, VLong zNew) : x(xNew), y(yNew), z(zNew) {}
        VDouble getx() const
        {
            return x / (VDouble)V_RADIX_POINT;
        }
        VDouble gety() const
        {
            return y / (VDouble)V_RADIX_POINT;
        }
        VDouble getz() const
        {
            return z / (VDouble)V_RADIX_POINT;
        }
        VVoid setx(VDouble xNew)
        {
            x = (VLong)(xNew * V_RADIX_POINT);
        }
        VVoid sety(VDouble yNew)
        {
            y = (VLong)(yNew * V_RADIX_POINT);
        }
        VVoid setz(VDouble zNew)
        {
            z = (VLong)(zNew * V_RADIX_POINT);
        }
        VBool operator==(_VPoint3 pt)
        {
            return x == pt.x && y == pt.y && z == pt.z;
        }
        VBool operator==(_VPoint3 pt) const
        {
            return x == pt.x && y == pt.y && z == pt.z;
        }
    } VPOINT3, *LPVPOINT3;

    // POINT 结构体定义

    typedef struct _VPointS3
    {
        VShort x; // X 轴坐标
        VShort y; // Y 轴坐标
        VShort z; // Z 轴坐标
        _VPointS3() : x(0), y(0), z(0) {}
        _VPointS3(VShort dx, VShort dy, VShort dz) : x(dx), y(dy), z(dz) {}
    } VPOINTS3, *LPVPOINTS3, vec3s;

    // POINTUS2 结构体定义
    typedef struct _VPointF2
    {
        VFloat x; // X 轴坐标
        VFloat y; // Y 轴坐标
        _VPointF2() : x(0), y(0) {}
        _VPointF2(VFloat dx, VFloat dy) : x(dx), y(dy) {}
    } VPOINTF2, *LPVPOINTF2, vec2f;

    // POINTUS2 结构体定义
    typedef struct _VPointF3
    {
        VFloat x; // X 轴坐标
        VFloat y; // Y 轴坐标
        VFloat z; // Z 轴坐标
        _VPointF3() : x(0.0), y(0.0), z(0.0) {}
        _VPointF3(VFloat dx, VFloat dy, VFloat dz) : x(dx), y(dy), z(dz) {}
        VBool operator==(_VPointF3 pt)
        {
            return fabs(x - pt.x) < 1e-6 && fabs(y - pt.y) < 1e-6 && fabs(z - pt.z) < 1e-6;
        }
    } VPOINTF3, *LPVPOINTF3, vec3f;

    inline _VPointF3 operator-(const _VPointF3 &l, const _VPointF3 r)
    {
        return _VPointF3(l.x - r.x, l.y - r.y, l.z - r.z);
    }

    inline _VPointF3 operator+(const _VPointF3 &l, const _VPointF3 r)
    {
        return _VPointF3(l.x + r.x, l.y + r.y, l.z + r.z);
    }

}
#endif
