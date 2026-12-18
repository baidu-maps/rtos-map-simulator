#pragma once
#include "FileUtilCommonInterface.h"
#include <string>
#include <vector>

class MapFileUtilImpl : public FileUtilCommonInterface {
public:
    MapFileUtilImpl();
    ~MapFileUtilImpl();

    bool rename(const std::string &old_name, const std::string &new_name) override;
    bool make_dir(const std::string &dirName) override;
    bool is_directory_exist(const std::string &dir_name) override;
    bool is_file_exist(const std::string &file_name) override;
    int get_free_storage_space() override;
    bool readdir(const std::string &dir_name, std::vector<std::string> &outNames) override;
};
