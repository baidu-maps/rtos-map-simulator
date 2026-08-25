#ifndef MAPSDK_COMMON_VIMAGE_H
#define MAPSDK_COMMON_VIMAGE_H

#include "rtos/v_type.h"
#include "ImageProviderCommonInterface.h"
#include <string>
#include <memory>

namespace baidu::rtos_map::image {
class VImage {
public:
    // 图像信息结构
    struct ImageInfo {
    std::string mImagePath;
    VInt width = 0;
    VInt height = 0;

        ImageInfo(const std::string& u, VInt w, VInt h) : mImagePath(u), width(w), height(h) {}
    };

private:
    ImageInfo info;
    std::shared_ptr<void> imageObj;
    bool isLoaded = false;

    // 全局图片创建能力提供者，由 SDK 按平台宏自动装配（见 LayerMgr）或应用侧手动注入
    static std::shared_ptr<ImageProviderCommonInterface> imageProvider_;

    bool loadImageByPath();
    bool loadImageByData(const char* data, VUInt dataSize, VInt w, VInt h);

public:
    VImage(const std::string& url_, VInt w, VInt h);
    VImage(const ImageInfo& imageInfo);
    VImage(const char* data, VUInt dataSize, VInt w, VInt h);

    VImage(const VImage&) = delete;
    VImage& operator=(const VImage&) = delete;

    VImage(VImage&&) = default;
    VImage& operator=(VImage&&) = default;

    ~VImage();

    static void SetImageProvider(std::shared_ptr<ImageProviderCommonInterface> provider);
    void setRenderData(std::shared_ptr<void> newData);

    VInt getWidth() const;
    VInt getHeight() const;
    std::string getUrl() const;
    const ImageInfo& getImageInfo() const;

    bool isImageLoaded() const;

    std::shared_ptr<void> getRenderData() const;
};
}
#endif // MAPSDK_COMMON_VIMAGE_H
