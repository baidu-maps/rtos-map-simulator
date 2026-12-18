#pragma once
#include <string>
#include <cstdint>

/**
 * @brief 文件操作通用接口抽象类
 * 
 * 定义了文件操作的标准接口，各平台需要实现此接口来提供具体的文件操作功能。
 * 该接口提供了文件的打开、读写、定位、删除等基本操作。
 */
class FileCommonInterface {
public:
    /**
     * @brief 文件打开模式枚举
     */
    enum class FileMode {
        READ_ONLY,   /// 只读模式
        WRITE_ONLY,  /// 只写模式
        APPEND_ONLY, /// 追加模式
        READ_WRITE,  /// 读写模式
        WRITE_READ,  /// 写读模式
        APPEND_READ  /// 追加读模式
    };

    /**
     * @brief 虚析构函数
     */
    virtual ~FileCommonInterface() = default;
    
    /**
     * @brief 打开文件
     * 
     * 以指定模式打开文件。如果文件不存在且模式允许，则创建文件。
     * 
     * @param mode 文件打开模式
     * @return true 打开成功，false 打开失败
     */
    virtual bool open(FileMode mode) = 0;
    
    /**
     * @brief 检查文件是否已打开
     * 
     * 检查当前文件对象是否已经打开了一个文件。
     * 
     * @return true 文件已打开，false 文件未打开
     */
    virtual bool is_opened() const = 0;
    
    /**
     * @brief 关闭文件
     * 
     * 关闭当前打开的文件，释放相关资源。
     * 
     * @return true 关闭成功，false 关闭失败
     */
    virtual bool close() = 0;
    
    /**
     * @brief 读取文件
     * 
     * 从当前文件位置读取指定数量的字节到缓冲区。
     * 
     * @param buf 读取缓冲区指针
     * @param count 要读取的字节数
     * @return 成功返回实际读取的字节数，失败返回-1
     */
    virtual int read(void *buf, int count) = 0;
    
    /**
     * @brief 写入文件
     * 
     * 将缓冲区中的数据写入到当前文件位置。
     * 
     * @param buf 写入缓冲区指针
     * @param count 要写入的字节数
     * @return 成功返回实际写入的字节数，失败返回-1
     */
    virtual int write(const void *buf, int count) = 0;
    
    /**
     * @brief 获取文件大小
     * 
     * 获取当前文件的长度，单位为字节。
     * 
     * @return 成功返回文件大小，失败返回-1
     */
    virtual int get_size() const = 0;
    
    /**
     * @brief 获取文件指针位置
     * 
     * 获取当前文件指针的位置。
     * 
     * @return 成功返回文件指针位置，失败返回-1
     */
    virtual int get_position() const = 0;
    
    /**
     * @brief 设置文件指针位置
     * 
     * 将文件指针移动到指定位置。
     * 
     * @param offset 偏移量
     * @param whence 偏移起始位置（0:文件开头，1:当前位置，2:文件结尾）
     * @return 成功返回0，失败返回-1
     */
    virtual int seek(int offset, int whence) = 0;
    
    /**
     * @brief 移动文件指针到文件开头
     * 
     * 将文件指针移动到文件开头位置。
     * 
     * @return 成功返回0，失败返回-1
     */
    virtual int seek_to_begin() = 0;
    
    /**
     * @brief 移动文件指针到文件结尾
     * 
     * 将文件指针移动到文件结尾位置。
     * 
     * @return 成功返回文件指针位置，失败返回-1
     */
    virtual int seek_to_end() = 0;
    
    /**
     * @brief 检查文件是否存在
     * 
     * 检查指定文件是否存在。
     * 
     * @return true 文件存在，false 文件不存在
     */
    virtual bool exists() const = 0;
    
    /**
     * @brief 删除文件
     * 
     * 删除当前文件对象对应的文件。
     * 
     * @return true 删除成功，false 删除失败
     */
    virtual bool remove() = 0;
    
    /**
     * @brief 重命名文件
     * 
     * 将当前文件重命名为新名称。
     * 
     * @param newName 新文件名
     * @return true 重命名成功，false 重命名失败
     */
    virtual bool rename_to(const std::string &newName) = 0;
}; 