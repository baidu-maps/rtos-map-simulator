#include "base/MapFileImpl.h"

#include <cstdio>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#ifndef F_OK
#define F_OK 0
#endif
#else
#include <unistd.h>
#endif

class MapFileImpl::Impl {
public:
    explicit Impl(std::string fn) : fileName(std::move(fn)) {}
    std::string fileName;
    FILE* fp{nullptr};
};

namespace {
const char* ToMode(FileCommonInterface::FileMode mode) {
    switch (mode) {
        case FileCommonInterface::FileMode::READ_ONLY: return "rb";
        case FileCommonInterface::FileMode::WRITE_ONLY: return "wb";
        case FileCommonInterface::FileMode::APPEND_ONLY: return "ab";
        case FileCommonInterface::FileMode::READ_WRITE: return "rb+";
        case FileCommonInterface::FileMode::WRITE_READ: return "wb+";
        case FileCommonInterface::FileMode::APPEND_READ: return "ab+";
        default: return "rb";
    }
}
}

MapFileImpl::MapFileImpl(const std::string& file_name) : pImpl(new Impl(file_name)) {}
MapFileImpl::~MapFileImpl() { close(); }

bool MapFileImpl::open(FileMode mode) {
    close();
    pImpl->fp = std::fopen(pImpl->fileName.c_str(), ToMode(mode));
    return pImpl->fp != nullptr;
}

bool MapFileImpl::is_opened() const { return pImpl->fp != nullptr; }

bool MapFileImpl::close() {
    if (!pImpl->fp) {
        return true;
    }
    int rc = std::fclose(pImpl->fp);
    pImpl->fp = nullptr;
    return rc == 0;
}

int MapFileImpl::read(void* buf, int count) {
    return pImpl->fp ? static_cast<int>(std::fread(buf, 1, count, pImpl->fp)) : -1;
}

int MapFileImpl::write(const void* buf, int count) {
    return pImpl->fp ? static_cast<int>(std::fwrite(buf, 1, count, pImpl->fp)) : -1;
}

int MapFileImpl::get_size() const {
    struct stat st {};
    if (stat(pImpl->fileName.c_str(), &st) != 0) {
        return -1;
    }
    return static_cast<int>(st.st_size);
}

int MapFileImpl::get_position() const {
    return pImpl->fp ? static_cast<int>(std::ftell(pImpl->fp)) : -1;
}

int MapFileImpl::seek(int offset, int whence) {
    return pImpl->fp ? std::fseek(pImpl->fp, offset, whence) : -1;
}

int MapFileImpl::seek_to_begin() { return seek(0, SEEK_SET); }
int MapFileImpl::seek_to_end() { return pImpl->fp ? std::fseek(pImpl->fp, 0, SEEK_END) : -1; }

bool MapFileImpl::exists() const {
#ifdef _WIN32
    return ::_access(pImpl->fileName.c_str(), F_OK) == 0;
#else
    return ::access(pImpl->fileName.c_str(), F_OK) == 0;
#endif
}

bool MapFileImpl::remove() { return std::remove(pImpl->fileName.c_str()) == 0; }
bool MapFileImpl::rename_to(const std::string& newName) { return std::rename(pImpl->fileName.c_str(), newName.c_str()) == 0; }
