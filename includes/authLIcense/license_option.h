//
//  license_option.h
//  License
//
//  Created by zhangbaojin on 2023/11/21.
//

#ifndef LICENSE_OPTION_H
#define LICENSE_OPTION_H

#include <string>

namespace baidu::rtos_map::license
{

    /**
     * @class LicenseOption
     * @brief 请求license参数
     */
    class LicenseOption
    {
    public:
        /**
         * @brief 构造函数
         */
        LicenseOption();

        /**
         * @brief 析构函数
         */
        ~LicenseOption();

    public:
        /**
         * @brief 厂商ak，必填；
         */
        std::string ak;

        /**
         * @brief 设备ID，必填；
         */
        std::string device_id;

        /**
         * @brief 设备型号;
         */
        std::string mode;
        /**
         * @brief 系统OS版本号;
         */
        std::string os_version;
        /**
         * @brief  app版本号;
         */
        std::string app_version;

    public:
        /**
         * @brief 检查 LicenseOption 是否有效
         * @return  LicenseOption 是否有效
         */
        bool isValid() const;
    };
}

#endif // LICENSE_OPTION_H
