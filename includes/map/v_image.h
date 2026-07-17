#ifndef MAPSDK_COMMON_VIMAGE_H
#define MAPSDK_COMMON_VIMAGE_H

// #include "v_define.h"
// #include "utils/v_log.h"
#include "rtos/v_type.h"
#include <string>
#include <memory>
#include <functional>

#if defined(HONOR_PLATFORM)
#include "honor_image.h"
// #define IMAGE_TYPE OHOS::BDMapImage
#define IMAGE_TYPE std::string
#elif defined(SIKEY_PLATFORM)
#define IMAGE_TYPE std::string
#else
#ifndef IMAGE_TYPE
// #define IMAGE_TYPE sglui::gfx::Image
#define IMAGE_TYPE std::string
#endif
#endif


namespace baidu::rtos_map::image {
class VImage {
public:
    // 图像创建函数类型
    using ImageCreateByPathFunc = std::function<std::shared_ptr<IMAGE_TYPE>(const std::string&, VInt, VInt)>;
    using ImageCreateByDataFunc = std::function<std::shared_ptr<IMAGE_TYPE>(const char*, VUInt, VInt, VInt)>;

    void setRenderData(std::shared_ptr<IMAGE_TYPE> newData);
    // 图像信息结构
    struct ImageInfo {
    std::string mImagePath;
    VInt width = 0;
    VInt height = 0;

        ImageInfo(const std::string& u, VInt w, VInt h) : mImagePath(u), width(w), height(h) {}
    };

private:
    ImageInfo info;
    std::shared_ptr<IMAGE_TYPE> imageObj;
    bool isLoaded = false;

    // 静态创建函数，由外部在程序初始化时设置（定义见 v_image.cpp）
    static ImageCreateByPathFunc createFuncByPath;
    static ImageCreateByDataFunc createFuncByData;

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

    static void SetImageCreateByPathFunc(ImageCreateByPathFunc func);
    static void SetImageCreateByDataFunc(ImageCreateByDataFunc func);

    VInt getWidth() const;
    VInt getHeight() const;
    std::string getUrl() const;
    const ImageInfo& getImageInfo() const;

    bool isImageLoaded() const;

    std::shared_ptr<void> getRenderData() const;
};
}
#endif // MAPSDK_COMMON_VIMAGE_H
