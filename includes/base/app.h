#ifndef APP_H
#define APP_H

#include <string>
#include <vector>
#include "v_define.h"

namespace baidu::rtos_map::base::app
{
    extern std::string packageName;
    void setPackageName(const std::string& name);
    std::string getAppCachePath();
    std::string getResPath();
}

#endif // APP_H
