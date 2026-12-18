//
//  map_offline_types.h
//  Offline map — 对外/内部共用的类型定义
//

#ifndef MAP_OFFLINE_TYPES_H
#define MAP_OFFLINE_TYPES_H

#include <cstdint>
#include <functional>
#include <string>
#include <memory>
#include "../utils/geo/rect.h"
namespace baidu::rtos_map::offline {
using namespace baidu::rtos_map::utils::geo;

/**
 * @brief 离线包下载任务状态（进度回调与会话管理用）
 */
enum class MapOfflineDownloadStatus {
    Unknown = 0,
    NOT_DOWNLOADED,
    Queued,
    Downloading,
    Paused,
    Completed,
    Failed,
    Cancelled,
};

enum class MapOfflineRemoveFileStatus : int
{
    Ok = 0,
    CityNotExist,
    FileNotExist,
    TypeNotExist
};

enum class MapOfflineGetVersionCode : int
{
    Ok = 0,
    TokenEmpty = 1,
    RequestErr = 2,
    HttpFailed = 3,
    WriteFailed = 4,
};

/** StartDownloadByCityName 同步返回值（0 表示已提交异步下载任务） */
enum class MapOfflineStartDownloadCode : int
{
    Ok = 0,
    InvalidCityId = 1,
    CachePathEmpty = 2,
    MkdirFailed = 3,
    /** BNetwork_fetch / HttpClient 提交失败（未进入异步回调） */
    AsyncSubmitFailed = 4,
    /** 城市 ID 不在可下载列表中 */
    NotInDownloadableList = 5,
    /** 本地记录 cursize 与 .tmp 文件大小不一致 */
    CurSizeNotMatchTmpFile = 6,
    /** 本地包异常或版本过期，须先 DeleteDownloadedCityPackageFile 再重试 */
    OfflinePackageNeedDelete = 7,
    /** 当前已有任务正在下载 */
    CityPkgDownloading = 8,
    /** 无可下载城市列表，应先 RequestVersion */
    NoDownloadableCityList = 9,
};

enum class MapOfflineGetVersionResponseStatus : int
{
    Ok = 0,
    InvalidToken = 2
};

struct OfflineCityInfo
{
    int id = 0;  // 城市ID
    int size = 0;  // 城市数据大小
    int downedSize = 0; // 已下载大小
    std::string name = "";  // 城市名称
    std::string pinyin = "";  // 城市拼音
    // std::string firstChar;
    std::string province = "";  // 省份名称
    std::string ver = "";  // 版本号
    MapOfflineDownloadStatus status = MapOfflineDownloadStatus::Unknown;  // 下载状态
};

/**
 * @brief 下载进度回调
 */
using MapOfflineDownloadProgressCallback = std::function<void(
    const std::string &cityName,
    MapOfflineDownloadStatus status,
    int progressPercent,
    int64_t downloadedBytes,
    int64_t totalBytes)>;

using MapOfflineRequestVersionCallback = std::function<void(const MapOfflineGetVersionCode &errCode)>;

struct OfflineCityRecord
{
    // 以下部分为请求访问
    VInt m_nID;              // 城市ID
    std::string m_strName;   // 城市名称
    std::string m_strPinyin; // 城市拼音
    std::string m_strChar;   // 城市首字母
    VULong m_ulX;            // 城市中心X
    VULong m_ulY;            // 城市中心Y
    VInt m_nSize;            // 城市数据大小
    VRect m_rcBound;         // 数据地理范围
    std::string m_strProvince;  // 省份名称
    std::string m_strVer;    // 版本号
    MapOfflineDownloadStatus m_nStatus; // 下载状态

    OfflineCityRecord() : m_nID(0), m_strName(""), m_strPinyin(""), m_strChar(""), m_ulX(0), m_ulY(0), m_nSize(0), m_rcBound(), m_strProvince(""), m_strVer(""), m_nStatus{MapOfflineDownloadStatus::Unknown} {};

    OfflineCityInfo convert2DownloadedInfo() const;
    OfflineCityInfo convert2DownloadableInfo() const;
    bool isInCity(const VDPOINT &mcPoint) const;
    std::string getCityFilePath() const;
    std::string getCityTmpFilePath() const;
    int getCurSize() const;
    bool offlinePackageExists() const;
    void updateRecord(const std::shared_ptr<OfflineCityRecord> record);
};

}  // namespace baidu::rtos_map::offline

#endif  // MAP_OFFLINE_TYPES_H