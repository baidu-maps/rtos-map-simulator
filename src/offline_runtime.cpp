#include "offline_runtime.h"

#include <algorithm>
#include <unordered_map>

#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
#include "offline/map_offline_api.h"
#include "offline/map_offline_types.h"
#endif
#if ENABLE_MAPSDK
#include "freertos_app.h"
#endif

namespace {
#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
int ToStatusInt(baidu::rtos_map::offline::MapOfflineDownloadStatus status) {
    return static_cast<int>(status);
}
#endif
}

void OfflineRuntime::EnterDemo() {
    EnsureCallbacksRegistered();
    RefreshCitiesInternal(true);
}

void OfflineRuntime::RefreshCities() {
    RefreshCitiesInternal(true);
}

void OfflineRuntime::RefreshCitiesInternal(bool request_version) {
#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
    using namespace baidu::rtos_map::offline;
    MapOfflineApi* api = MapOfflineApi::GetInstance();
    if (!api) {
        std::lock_guard<std::mutex> lk(mu_);
        snapshot_.status_text = "offline api unavailable";
        snapshot_.cities.clear();
        return;
    }
    if (request_version) {
        const int rc = api->RequestVersion([this](const MapOfflineGetVersionCode& code) {
            OnVersionReady(static_cast<int>(code));
        });
        {
            std::lock_guard<std::mutex> lk(mu_);
            snapshot_.cities.clear();
            if (rc == 0) {
                snapshot_.status_text = "requesting offline version...";
                std::fprintf(stderr,
                             "[Offline] RequestVersion submitted, wait for version callback\n");
            } else {
                snapshot_.status_text = "request version failed: " + std::to_string(rc);
                std::fprintf(stderr, "[Offline] RequestVersion failed immediately, rc=%d\n", rc);
            }
        }
        // 可下载列表依赖 get_version 写入 OfflineDownloadableRecordList.json，须等回调再拉列表。
        return;
    }

    std::vector<OfflineCityInfo> downloadable;
    std::vector<OfflineCityInfo> downloaded;
    api->GetDownloadableCityList(downloadable);
    api->GetDownloadedCityList(downloaded);

    std::unordered_map<std::string, OfflineCityInfo> downloaded_map;
    for (const auto& city : downloaded) {
        downloaded_map[city.name] = city;
    }

    OfflineRuntimeSnapshot next_snapshot;
    for (const auto& city : downloadable) {
        OfflineCityViewItem item;
        item.city_name = city.name;
        item.total_bytes = city.size;
        item.progress_percent = 0;
        item.status_text = StatusToText(ToStatusInt(city.status));
        item.can_download = (city.status == MapOfflineDownloadStatus::NOT_DOWNLOADED ||
                             city.status == MapOfflineDownloadStatus::Failed ||
                             city.status == MapOfflineDownloadStatus::Cancelled);

        auto it = downloaded_map.find(city.name);
        if (it != downloaded_map.end()) {
            item.downloaded_bytes = it->second.downedSize;
            if (item.total_bytes > 0) {
                item.progress_percent = static_cast<int>(
                    (100LL * item.downloaded_bytes) / std::max<int64_t>(item.total_bytes, 1));
            }
            item.status_text = StatusToText(ToStatusInt(it->second.status));
            item.can_download = (it->second.status != MapOfflineDownloadStatus::Completed);
            item.can_delete = (it->second.status != MapOfflineDownloadStatus::Queued &&
                               it->second.status != MapOfflineDownloadStatus::Downloading);
        }
        next_snapshot.cities.push_back(item);
    }
    next_snapshot.status_text = "offline cities refreshed";
    std::fprintf(stderr, "[Offline] city list refreshed, count=%zu\n", next_snapshot.cities.size());

    std::lock_guard<std::mutex> lk(mu_);
    snapshot_ = std::move(next_snapshot);
#else
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.status_text = "offline not enabled in mapsdk";
    snapshot_.cities.clear();
#endif
}

bool OfflineRuntime::StartDownload(const std::string& city_name) {
#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
    using namespace baidu::rtos_map::offline;
    MapOfflineApi* api = MapOfflineApi::GetInstance();
    if (!api) {
        return false;
    }
    const int rc = api->StartDownloadByCityName(city_name);
    {
        std::lock_guard<std::mutex> lk(mu_);
        snapshot_.status_text = (rc == 0) ? ("downloading: " + city_name) : ("download failed: " + city_name);
    }
    return rc == 0;
#else
    (void)city_name;
    return false;
#endif
}

bool OfflineRuntime::DeleteCityPackage(const std::string& city_name) {
#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
    using namespace baidu::rtos_map::offline;
    MapOfflineApi* api = MapOfflineApi::GetInstance();
    if (!api) {
        return false;
    }
    const int rc = api->DeleteDownloadedCityPackageFile(city_name);
    {
        std::lock_guard<std::mutex> lk(mu_);
        snapshot_.status_text = (rc == 0) ? ("deleted: " + city_name) : ("delete failed: " + city_name);
    }
    RefreshCitiesInternal(false);
    return rc == 0;
#else
    (void)city_name;
    return false;
#endif
}

OfflineRuntimeSnapshot OfflineRuntime::Snapshot() const {
    std::lock_guard<std::mutex> lk(mu_);
    return snapshot_;
}

void OfflineRuntime::EnsureCallbacksRegistered() {
    std::lock_guard<std::mutex> lk(mu_);
    if (callbacks_registered_) {
        return;
    }
    callbacks_registered_ = true;
#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
    using namespace baidu::rtos_map::offline;
    MapOfflineApi* api = MapOfflineApi::GetInstance();
    if (!api) {
        return;
    }
    api->RegisterDownloadProgressCallback(
        [this](const std::string& city_name,
               MapOfflineDownloadStatus status,
               int progress_percent,
               int64_t downloaded_bytes,
               int64_t total_bytes) {
            OnDownloadProgress(city_name,
                               static_cast<int>(status),
                               progress_percent,
                               downloaded_bytes,
                               total_bytes);
        });
#endif
}

void OfflineRuntime::OnVersionReady(int code) {
#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
    // SDK 网络回调在主线程队列执行；此处再投递一次，保证刷新 UI 快照并触发渲染事件。
    EnqueueMainThreadMapWork([this, code]() {
        if (code != 0) {
            std::lock_guard<std::mutex> lk(mu_);
            snapshot_.status_text = "version request failed: " + std::to_string(code);
            snapshot_.cities.clear();
            std::fprintf(stderr, "[Offline] version callback failed, code=%d\n", code);
            (void)PostMapRenderEvent();
            return;
        }
        std::fprintf(stderr, "[Offline] version callback ok, refreshing city list\n");
        RefreshCitiesInternal(false);
        (void)PostMapRenderEvent();
    });
#endif
}

void OfflineRuntime::OnDownloadProgress(const std::string& city_name,
                                        int status,
                                        int progress_percent,
                                        int64_t downloaded_bytes,
                                        int64_t total_bytes) {
#if ENABLE_MAPSDK && defined(ENABLE_OFFLINE)
    using namespace baidu::rtos_map::offline;
    std::lock_guard<std::mutex> lk(mu_);
    for (auto& city : snapshot_.cities) {
        if (city.city_name == city_name) {
            // 失败回调可能传入 -1，保留上一次有效进度，避免 UI 回退为 0%。
            if (progress_percent >= 0) {
                city.progress_percent = std::clamp(progress_percent, 0, 100);
            }
            if (downloaded_bytes >= 0) {
                city.downloaded_bytes = downloaded_bytes;
            }
            if (total_bytes > 0) {
                city.total_bytes = total_bytes;
            }
            city.status_text = StatusToText(status);
            auto st = static_cast<MapOfflineDownloadStatus>(status);
            city.can_download = (st == MapOfflineDownloadStatus::NOT_DOWNLOADED ||
                                 st == MapOfflineDownloadStatus::Failed ||
                                 st == MapOfflineDownloadStatus::Cancelled);
            city.can_delete = (st != MapOfflineDownloadStatus::Queued &&
                               st != MapOfflineDownloadStatus::Downloading);
            break;
        }
    }
    snapshot_.status_text = city_name + " progress updated";
#endif
}

std::string OfflineRuntime::StatusToText(int status) {
    switch (status) {
        case 1: return "NOT_DOWNLOADED";
        case 2: return "Queued";
        case 3: return "Downloading";
        case 4: return "Paused";
        case 5: return "Completed";
        case 6: return "Failed";
        case 7: return "Cancelled";
        default: return "Unknown";
    }
}
