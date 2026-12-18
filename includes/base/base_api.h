#ifndef BASE_API_H
#define BASE_API_H

#include <memory>
#include <string>
#include "coordtype/coordtype.h"

namespace baidu::rtos_map::base {

class BaseApi {
public:
    static BaseApi* GetInstance();
    void SetPackageName(const std::string& name);
    std::string GetPackageName() const;
    std::string GetAppCachePath() const;
    std::string GetMapVersion() const;
    VDPOINT ConvertCoord(const VDPOINT& point, coordtype::CoordType fromType, coordtype::CoordType toType);
};

}

#endif