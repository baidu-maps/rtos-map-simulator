#ifndef _SIMULATOR_IMAGE_H
#define _SIMULATOR_IMAGE_H

#include <cstdint>
#include "bd_map_adapter.h"

namespace OHOS {

enum BD_COLOR_MODE {
    BD_COLOR_ARGB8888 = 0,       /* ARGB8888 color mode */
    BD_COLOR_RGB888,             /* RGB888 color mode   */
    BD_COLOR_RGB565,             /* RGB565 color mode   */
    BD_COLOR_ARGB1555,           /* ARGB1555 color mode */
    BD_COLOR_ARGB4444,           /* ARGB4444 color mode */
    BD_COLOR_L8,                 /* L8 color mode       */
    BD_COLOR_AL44,               /* AL44 color mode     */
    BD_COLOR_AL88,               /* AL88 color mode     */
    BD_COLOR_L4,                 /* L4 color mode       */
    BD_COLOR_A8,                 /* A8 color mode       */
    BD_COLOR_A4,                 /* A4 color mode       */
    BD_COLOR_L2,                 /* 2-bit grayscale (luminance) color */
    BD_COLOR_BW1,                /* 1-bit color mode    */
    BD_COLOR_TSC6,               /* TSC6 color mode     */
    BD_COLOR_TSC6A,              /* TSC6A color mode    */
};

struct BD_ImageHeader {
    /**
     * The first 8 bit is very important to distinguish the different source types.
     * For more info see `GetSrcType()`
     */
    uint32_t cf : 5;         /* Color format，参考COLOR_MODE枚举 */
    uint32_t alwaysZero : 3; /* 默认设置为0 */
    uint32_t isNewVer : 1;   /* 默认设置为0 */
    uint32_t isCompress : 1; /* 图片是否经过压缩 */
    uint32_t w : 11;         /* Width of the image map */
    uint32_t h : 11;         /* Height of the image map */
};

/**
 * Image header it is compatible with
 * the result image converter utility
 */
struct BD_ImageInfo {
    BD_ImageHeader header;
    uint32_t data_size;
    const uint8_t* data;
};

class BDMapImage : public BDMapHeapBase {
public:
    /**
     * @brief 构造函数
     *
     * @since 1.0
     * @version 1.0
     */
    BDMapImage();

    /**
     * @brief 析构函数
     *
     * @since 1.0
     * @version 1.0
     */
    virtual ~BDMapImage();

    /**
     * @brief 获取imageInfo
     *
     * @return imageInfo
     *
     * @since 1.0
     * @version 1.0
     */
    const BD_ImageInfo* GetImageInfo() const
    {
        return imageInfo_;
    }

    /**
     * @brief 设置imageInfo
     *
     * @param src
     * @return  是否设置成功, true表示设置成功，false表示设置失败
     *
     * @since 1.0
     * @version 1.0
     */
    bool SetImageInfo(const BD_ImageInfo* src);

protected:
    const BD_ImageInfo* imageInfo_;
};

} // namespace OHOS
#endif // _SIMULATOR_IMAGE_H