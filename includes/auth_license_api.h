//
//  auth_license_api.h
//  Auth & License
//
//  Unified API for Authentication and License Module
//  Aggregates MapAuth and MapLicenseManager functionality into a single interface
//

#ifndef AUTH_LICENSE_API_H
#define AUTH_LICENSE_API_H

#include <string>
#include <functional>
#include "authLIcense/map_auth_error_code.h"
#include "authLIcense/license_option.h"
#include "authLIcense/license_callback.h"

namespace baidu::rtos_map::auth
{
    using namespace baidu::rtos_map::license;

    /**
     * @brief 定义认证回调函数类型
     */
    using MapAuthCallback = std::function<void(MapAuthErrorCode errorCode)>;

    /**
     * @class AuthLicenseApi
     * @brief Unified API for authentication and license module
     * 
     * This class provides a single interface for all authentication and license functionalities,
     * aggregating functionality from MapAuth and MapLicenseManager.
     */
    class AuthLicenseApi
    {
    public:
        /**
         * @brief Get singleton instance of AuthLicenseApi
         * @return Pointer to the singleton instance
         */
        static AuthLicenseApi* GetInstance();

        // ============== Authentication Methods ==============

        /**
         * @brief Set authentication key (AK)
         * @param ak The authentication key to set
         */
        void SetAk(const std::string& ak);

        /**
         * @brief Get authentication key (AK)
         * @return The current authentication key
         */
        std::string GetAk() const;

        /**
         * @brief Set mcode
         * @param mcode The mcode to set
         */
        // void SetMcode(const std::string& mcode);

        /**
         * @brief Get mcode
         * @return The current mcode
         */
        std::string GetMcode() const;

        /**
         * @brief Get authentication token
         * @return The current authentication token
         */
        std::string GetToken() const;

        /**
         * @brief Authenticate with the server
         * @param callback The callback function to invoke with authentication result
         */
        void Authenticate(const MapAuthCallback& callback);

        // ============== License Methods ==============

    /**
     * @brief Request license
     * @param callback The callback function to invoke when license request completes
     */
    void RequestLicense(const LicenseCompletionCallback& callback);

        /**
         * @brief Check if permission is granted
         * @return True if permission is granted, false otherwise
         */
        bool CheckPermission();

        /**
         * @brief Destroy license properties when necessary
         */
        void DestroyLicenseProperties();

    private:
        /**
         * @brief Private constructor (singleton pattern)
         */
        AuthLicenseApi() = default;

        /**
         * @brief Deleted copy constructor
         */
        AuthLicenseApi(const AuthLicenseApi&) = delete;

        /**
         * @brief Deleted assignment operator
         */
        AuthLicenseApi& operator=(const AuthLicenseApi&) = delete;
    };

}  // namespace baidu::rtos_map::auth

#endif  // AUTH_LICENSE_API_H
