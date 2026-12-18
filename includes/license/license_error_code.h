//
//  license_error_code.h
//  Auth
//
//  Created by zhangbaojin on 2024/01/31.
//

#ifndef LICENSE_ERROR_CODE_H
#define LICENSE_ERROR_CODE_H

namespace baidu::rtos_map::license
{
    /**
     * @brief 网络状态码
     */
    enum class LicenseErrorCode
    {
        NO_ERROR = 0,        /**< @brief 正常返回 */
        INTERNAL_ERROR,      /**< @brief 内部错误（不用 ERROR：易与平台宏同名） */
        PARAMETER_ERROR,     /**< @brief 参数错误 */
        MODE_ERROR = 3,      /**< @brief 没有设置型号 */
        NO_QUOTA,            /**< @brief 没有quota */
        QUOTA_NO_ENOUGH,     /**< @brief quota不够 */
        QUOTA_INVALID = 6,   /**< @brief quota无效 */
        TIME_ERROR = 7,      /**< @brief 时间错误 */
        SIGN_ERROR = 8,      /**< @brief 签名错误 */
        NETWORK_ERROR = 100, /**< @brief 网络错误 */
        NETWORK_TIMEOUT,     /**< @brief 网络连接超时 */
        SERVER_ERROR,        /**< @brief 服务器错误 */
        UNKNOWN_ERROR = 1000 /**< @brief 未知错误 */
    };
}
#endif /* LICENSE_ERROR_CODE_H */