#pragma once

#include "image/ImageProviderCommonInterface.h"

class ImageProviderSimulatorImpl : public baidu::rtos_map::image::ImageProviderCommonInterface {
public:
    std::shared_ptr<void> CreateImageFromPath(const std::string& path, int width, int height) override;
    std::shared_ptr<void> CreateImageFromData(const char* data, unsigned int dataSize, int width, int height) override;
};
