#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

struct OfflineCityViewItem {
    std::string city_name;
    std::string status_text;
    int progress_percent{0};
    int64_t downloaded_bytes{0};
    int64_t total_bytes{0};
    bool can_download{false};
    bool can_delete{false};
};

struct OfflineRuntimeSnapshot {
    std::vector<OfflineCityViewItem> cities;
    std::string status_text{"offline idle"};
};

class OfflineRuntime {
public:
    void EnterDemo();
    void RefreshCities();
    bool StartDownload(const std::string& city_name);
    bool DeleteCityPackage(const std::string& city_name);
    OfflineRuntimeSnapshot Snapshot() const;

private:
    void RefreshCitiesInternal(bool request_version);
    void EnsureCallbacksRegistered();
    void OnVersionReady(int code);
    void OnDownloadProgress(const std::string& city_name,
                            int status,
                            int progress_percent,
                            int64_t downloaded_bytes,
                            int64_t total_bytes);
    static std::string StatusToText(int status);

    mutable std::mutex mu_;
    bool callbacks_registered_{false};
    OfflineRuntimeSnapshot snapshot_{};
};
