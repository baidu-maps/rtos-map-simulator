#ifndef MAPSDK_BASE_COORDTYPE_H
#define MAPSDK_BASE_COORDTYPE_H

#include "../v_point.h"
#include <string>

namespace baidu::rtos_map::coordtype {

    enum class CoordType {
        BD09LL,
        GCJ02,
        WGS84,
        BD09MC,
        GCJ02WebMercator,
        WGS84WebMercator
    };

    // global config for input/base coord types
    extern CoordType inputCoordType;
    extern CoordType baseCoordType;

    // convert point from fromType to toType
    VDPOINT convertCoord(const VDPOINT& point, CoordType fromType, CoordType toType);
    // uses inputCoordType -> baseCoordType (same as convertCoord(point, inputCoordType, baseCoordType))
    VDPOINT convertCoord(const VDPOINT& point);
    std::string coordtypeToString(CoordType type);

    std::string routeCoordtypeToString(CoordType type);

} // namespace baidu::rtos_map::coordtype

#endif // MAPSDK_BASE_COORDTYPE_H
