#include "image_provider_impl.h"

std::shared_ptr<void> ImageProviderSimulatorImpl::CreateImageFromPath(const std::string& path, int width, int height) {
    (void)width;
    (void)height;
    return std::make_shared<std::string>(path);
}

std::shared_ptr<void> ImageProviderSimulatorImpl::CreateImageFromData
(const char* data, unsigned int dataSize, int width, int height) {
    (void)data;
    (void)dataSize;
    (void)width;
    (void)height;
    return nullptr;
}
