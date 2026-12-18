//
//  map_offline_api.h
//  Offline map
//
//  离线地图下载与管理的对外接口；具体逻辑由 MapOfflineManager 实现
//

#ifndef MAP_OFFLINE_API_H
#define MAP_OFFLINE_API_H

#include "map_offline_types.h"

#include <functional>
#include <string>
#include <vector>

namespace baidu::rtos_map::offline {

/**
 * @class MapOfflineApi
 * @brief 离线地图：可下载/已下载城市列表、下载控制、网络恢复与进度回调
 */
class MapOfflineApi {
public:
    /**
     * @brief 单例
     */
    static MapOfflineApi* GetInstance();

    /**
     * @brief 获取可下载城市名称列表（服务器或本地索引，具体实现待定）
     * @param cityNames 输出：城市列表
     */
    void GetDownloadableCityList(std::vector<OfflineCityInfo> &cityRecords);

    /**
     * @brief 获取本机已下载完成的离线城市名称列表
     * @param cityNames 输出：城市列表
     */
    void GetDownloadedCityList(std::vector<OfflineCityInfo> &cityRecords);

    /**
     * @brief 按城市名批量查询离线信息（名称与 OfflineCityRecord::m_strName / 可下载列表一致）
     * @param cityNameVec 城市展示名列表
     * @param cityRecords 输出：与 cityNameVec 顺序一致，仅包含能匹配到的城市；会先清空再写入
     */
    void GetOfflineCityInfo(const std::vector<std::string>& cityNameVec,
                            std::vector<OfflineCityInfo>& cityRecords);

    /**
     * @brief 按城市名开始下载离线数据（须先出现在可下载城市列表中；名称与 SDK 内置城市映射一致，如「北京」）
     * @param cityName 服务端约定的城市展示名（如 "北京"），须与 SDK 内置城市名与 cityID 映射表一致
     * @return int，与 MapOfflineStartDownloadCode 一致：0 已提交异步下载；非 0 见 map_offline_types.h
     */
    int StartDownloadByCityName(const std::string& cityName);

    // /**
    //  * @brief 按城市名暂停下载
    //  * @param cityName 城市名
    //  * @return 0 成功；非 0 为错误码（预留）
    //  */
    // int PauseDownloadByCityName(const std::string& cityName);

    // /**
    //  * @brief 按城市名取消下载
    //  * @param cityName 城市名
    //  * @return 0 成功；非 0 为错误码（预留）
    //  */
    // 暂时只支持华为平台调用
    int CancelDownloadByCityName(const std::string& cityName);

    /**
     * @brief 请求离线包版本号（异步）
     * @param callback 回调函数，用于通知请求结果；传 nullptr 表示不接收回调
     * @return 0 成功；非 0 错误码（预留）
     */
    int RequestVersion(const MapOfflineRequestVersionCallback& callback = nullptr);

    /**
     * @brief 注册下载过程回调，用于向上层同步进度与状态
     * @param callback 回调；传空 function 表示注销
     */
    void RegisterDownloadProgressCallback(const MapOfflineDownloadProgressCallback& callback);

    /**
     * @brief 删除指定城市离线数据
     */
    int DeleteDownloadedCityPackageFile(const std::string& cityName);

    /**
     * @brief 判断范围是否完全落在已下载完成的离线城市数据范围内（支持跨多个城市拼接覆盖）
     * @param bound 经纬度四至
     * @return true 完全覆盖；false 未完全覆盖或无已下载城市
     */
    bool HasOfflineDataInBounds(const VRect& bound);

private:
    MapOfflineApi() = default;
    MapOfflineApi(const MapOfflineApi&) = delete;
    MapOfflineApi& operator=(const MapOfflineApi&) = delete;
};

}  // namespace baidu::rtos_map::offline

#endif  // MAP_OFFLINE_API_H
