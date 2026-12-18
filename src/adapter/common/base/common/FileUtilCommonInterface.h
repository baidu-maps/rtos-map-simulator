#pragma once
#include <string>
#include <vector>
#include <cstdint>

/**
 * @brief 文件工具操作通用接口抽象类
 * 
 * 定义了文件工具操作的标准接口，各平台需要实现此接口来提供具体的文件工具功能。
 * 该接口提供了文件系统操作、目录操作、存储空间查询等工具功能。
 */
class FileUtilCommonInterface {
public:
    /**
     * @brief 虚析构函数
     */
    virtual ~FileUtilCommonInterface() = default;
    
    /**
     * @brief 重命名文件
     * 
     * 将指定文件重命名为新名称。
     * 
     * @param old_name 原文件名
     * @param new_name 新文件名
     * @return true 重命名成功，false 重命名失败
     */
    virtual bool rename(const std::string &old_name, const std::string &new_name) = 0;
    
    /**
     * @brief 创建目录
     * 
     * 创建指定路径的目录。如果父目录不存在，则创建完整的目录路径。
     * 
     * @param dirName 目录名称
     * @return true 创建成功，false 创建失败
     */
    virtual bool make_dir(const std::string &dirName) = 0;
    
    /**
     * @brief 检查目录是否存在
     * 
     * 检查指定路径的目录是否存在。
     * 
     * @param dir_name 目录名称
     * @return true 目录存在，false 目录不存在
     */
    virtual bool is_directory_exist(const std::string &dir_name) = 0;
    
    /**
     * @brief 检查文件是否存在
     * 
     * 检查指定路径的文件是否存在。
     * 
     * @param file_name 文件名
     * @return true 文件存在，false 文件不存在
     */
    virtual bool is_file_exist(const std::string &file_name) = 0;
    
    /**
     * @brief 获取可用存储空间
     * 
     * 获取当前文件系统的可用存储空间大小。
     * 
     * @return 可用存储空间大小，单位字节。失败返回-1
     */
    virtual int get_free_storage_space() = 0;

    /**
     * @brief 列出目录下的文件名（不含路径，不含子目录递归）
     *
     * @param dir_name 目录路径
     * @param outNames 输出：目录下的文件名列表（含扩展名，不含目录路径）；不保证顺序
     * @return true 读取成功（目录存在且可访问，outNames 可能为空表示目录为空）
     *         false 读取失败（目录不存在或无权限等）
     */
    virtual bool readdir(const std::string &dir_name, std::vector<std::string> &outNames) = 0;
};