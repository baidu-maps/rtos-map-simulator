#ifndef PRELOAD_TILE_TYPE_H
#define PRELOAD_TILE_TYPE_H

#include <vector>
#include <memory>
#include <functional>
#include <string>

namespace baidu::rtos_map::view {

    /**
     * @struct TilePreloadInfo
     * @brief 瓦片预加载信息，包含瓦片详情及其数据来源
     */
    struct TilePreloadInfo
    {
        std::string tileInfo;        // 瓦片信息字符串（BaseTileInfo中tile字段调用to_string的返回值）
        std::string dataSource;      // 数据来源字符串（"MEMORY_CACHE"/"LOCAL_FILE"/"REMOTE_SERVER"/"UNKNOWN"）

        TilePreloadInfo() 
            : tileInfo(""),
              dataSource("UNKNOWN")
        {
        }
    };

    struct TilePreloadResponse
    {
        std::vector<std::shared_ptr<TilePreloadInfo>> tiles;          // 当前成功加载的瓦片信息（只包含dataBlock不为空的）
        int successCount;                             // 累计成功加载的瓦片数
        int failureCount;                             // 累计加载失败的瓦片数
        int totalCount;                               // 需要加载的总瓦片数
        int completedCount;                           // 已处理（成功+失败）的瓦片数
        bool isCompleted;                             // 是否已加载完成（completedCount == totalCount）
        int progressPercent;                          // 完成进度百分比 [0-100]，-1 表示预加载范围超限

        TilePreloadResponse()
            : successCount(0), failureCount(0), totalCount(0),
              completedCount(0), isCompleted(false), progressPercent(0)
        {
        }
    };

    /**
     * @typedef PreloadCallback
     * @brief 预加载回调函数类型
     */
    typedef std::function<void(const TilePreloadResponse&)> PreloadCallback;

} // namespace baidu::rtos_map::view

#endif // PRELOAD_TILE_TYPE_H