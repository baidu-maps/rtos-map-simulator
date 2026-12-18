//
//  license_callback.h
//  Auth
//
//  Created by zhangbaojin on 2024/01/31.
//

#ifndef LICENSE_CALLBACK_H
#define LICENSE_CALLBACK_H

#include "license_error_code.h"
#include <functional>

namespace baidu::rtos_map::license
{
    /**
     * @brief 定义 license 请求回调函数类型
     */
    using LicenseCompletionCallback = std::function<void(LicenseErrorCode errorCode)>;
}
#endif /* LICENSE_CALLBACK_H */
