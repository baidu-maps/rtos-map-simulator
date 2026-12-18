#include "base/MapFileUtilImpl.h"

#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <sys/stat.h>

#ifdef _WIN32
#include <windows.h>
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#ifndef S_ISREG
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#endif
#else
#include <sys/statvfs.h>
#endif

MapFileUtilImpl::MapFileUtilImpl() = default;
MapFileUtilImpl::~MapFileUtilImpl() = default;

bool MapFileUtilImpl::rename(const std::string& old_name, const std::string& new_name) {
    return std::rename(old_name.c_str(), new_name.c_str()) == 0;
}

bool MapFileUtilImpl::make_dir(const std::string& dirName) {
    if (dirName.empty()) {
        return false;
    }
    std::error_code ec;
    if (std::filesystem::create_directories(dirName, ec)) {
        return true;
    }
    if (!ec) {
        return std::filesystem::is_directory(dirName, ec);
    }
    return false;
}

bool MapFileUtilImpl::is_directory_exist(const std::string& dir_name) {
    struct stat st {};
    return stat(dir_name.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool MapFileUtilImpl::is_file_exist(const std::string& file_name) {
    struct stat st {};
    return stat(file_name.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

int MapFileUtilImpl::get_free_storage_space() {
#ifdef _WIN32
    ULARGE_INTEGER freeBytesAvailable{};
    if (!GetDiskFreeSpaceExA(".", &freeBytesAvailable, nullptr, nullptr)) {
        return -1;
    }
    constexpr ULONGLONG kKB = 1024ULL;
    return static_cast<int>(freeBytesAvailable.QuadPart / kKB);
#else
    struct statvfs fs {};
    if (statvfs(".", &fs) != 0) {
        return -1;
    }
    return static_cast<int>(fs.f_bavail * fs.f_frsize / 1024);
#endif
}

bool MapFileUtilImpl::readdir(const std::string& dir_name, std::vector<std::string>& outNames) {
    outNames.clear();
    std::error_code ec;
    if (!std::filesystem::is_directory(dir_name, ec) || ec) {
        return false;
    }
    for (const auto& entry : std::filesystem::directory_iterator(dir_name, ec)) {
        outNames.push_back(entry.path().filename().string());
    }
    return !ec;
}
