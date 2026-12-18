//
//  map_auth_error_code.h
//  Auth
//
//  Created by zhangbaojin on 2023/11/08.
//

#ifndef MAP_AUTH_ERROR_CODE_H
#define MAP_AUTH_ERROR_CODE_H

namespace baidu::rtos_map::auth
{

    /**
     * @enum MapAuthErrorCode
     * @brief 鉴权结果状态码
     * 更多鉴权状态码请参考：http://lbsyun.baidu.com/index.php?title=webapi/appendix
     */
    enum class MapAuthErrorCode
    {
        /**
         * @brief 未知错误
         */
        UNKNOWN_ERROR = -10000,
        /**
         *  @brief 链接服务器错误
         */
        CONNECT_ERROR = -300,
        /**
         * @brief 服务返回数据异常
         */
        DATA_ERROR = -200,
        /**
         * @brief 授权验证通过
         */
        OK = 0,
        /**
         * @brief 服务器内部错误
         */
        SERVER_ERROR = 1,
        /**
         * @brief 请求参数非法
         */
        PARAM_INVALID = 2,
        /**
         * @brief 权限校验失败
         */
        VERIFY_FAILURE = 3,
        /**
         * @brief 配额校验失败
         */
        QUOTA_FAILURE = 4,
        /**
         * @brief ak不存在或者非法
         */
        AK_FAILURE = 5,
        /**
         * @brief 数据解析失败
         */
        PARSE_PROTO_FAILURE = 8,
        /**
         * @brief 高级权限校验失败
         */
        PERMISSION_DENIED = 9,
        /**
         * @brief ak不存在
         */
        KEY_ERROR = 101,
        /**
         * @brief mcode签名值不正确
         */
        MCODE_ERROR = 102,
        /**
         * @brief APP不存在，AK有误请检查再重试
         */
        UID_KEY_ERROR = 200,
        /**
         * @brief APP被用户自己禁用，请在控制台解禁
         */
        KEY_FORBIDEN = 201,
        /**
         * @brief APP被服务端管理员删除
         */
        KEY_DENY_BY_SERVER = 202,
        /**
         * @brief APP类型错误
         */
        APP_TYPE_ERROR = 203,
        /**
         * @brief APP IP校验失败
         */
        APP_IP_CHECK_FAILURE = 210,
        /**
         * @brief APP SN校验失败
         */
        APP_SN_CHECK_FAILURE = 211,
        /**
         * @brief APP 服务被禁用
         */
        APP_SERVICE_DISABLED = 240,
        /**
         * @brief 用户不存在
         */
        USER_NOT_EXIST = 250,
        /**
         * @brief 用户被自己删除
         */
        USER_DELETED_BY_SELF = 251,
        /**
         * @brief 用户被服务端管理员删除
         */
        USER_DENY_BY_SERVER = 252,
        /**
         * @brief 服务不存在
         */
        SERVICE_NOT_EXIST = 260,
        /**
         * @brief 服务被禁用
         */
        SERVICE_DISABLED = 261,
        /**
         * @brief 天配额超限，限制访问
         */
        QUOTA_EXCEEDED = 302,
        /**
         * @brief 当前并发量已经超过约定并发配额，限制访问
         */
        CONCURRENT_EXCEEDED = 401
    };

} // namespace baidu::rtos_map::auth

#endif /* MAP_AUTH_ERROR_CODE_H */
