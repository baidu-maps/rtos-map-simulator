#pragma once
#include "FileCommonInterface.h"
#include <string>
#include <memory>

class MapFileImpl : public FileCommonInterface {
public:
    MapFileImpl(const std::string &file_name);
    ~MapFileImpl();

    bool open(FileMode mode) override;
    bool is_opened() const override;
    bool close() override;
    int read(void *buf, int count) override;
    int write(const void *buf, int count) override;
    int get_size() const override;
    int get_position() const override;
    int seek(int offset, int whence) override;
    int seek_to_begin() override;
    int seek_to_end() override;
    bool exists() const override;
    bool remove() override;
    bool rename_to(const std::string &newName) override;

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};
