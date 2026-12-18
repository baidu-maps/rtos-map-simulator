#ifndef IMAGE_PROVIDER_COMMON_INTERFACE_H
#define IMAGE_PROVIDER_COMMON_INTERFACE_H

#include <memory>
#include <string>

namespace baidu::rtos_map::image {

/**
 * @brief 图片创建能力抽象接口
 *
 * 各平台在 src/adapter/platform/<平台>/image/ 下提供实现，
 * 通过 VImage::SetImageProvider 注入。返回值统一用 shared_ptr<void>
 * 类型抹平，具体类型由 Canvas 侧 drawImage 实现按平台 static_cast 回转。
 */
class ImageProviderCommonInterface {
public:
    virtual ~ImageProviderCommonInterface() = default;

    /**
     * @brief 从文件路径创建图像
     * @param path 图片文件路径
     * @param width 目标宽度
     * @param height 目标高度
     * @return 创建成功返回图像数据句柄，失败返回 nullptr
     */
    virtual std::shared_ptr<void> CreateImageFromPath(const std::string& path, int width, int height) = 0;

    /**
     * @brief 从内存数据创建图像
     * @param data 图片原始数据指针
     * @param dataSize 数据长度（字节）
     * @param width 目标宽度
     * @param height 目标高度
     * @return 创建成功返回图像数据句柄，失败返回 nullptr
     */
    virtual std::shared_ptr<void> CreateImageFromData(const char* data, unsigned int dataSize, int width, int height) = 0;
};

} // namespace baidu::rtos_map::image

#endif // IMAGE_PROVIDER_COMMON_INTERFACE_H
