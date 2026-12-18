#include "geocode_search_runtime.h"

#if ENABLE_MAPSDK
#include "search/search_api.h"
#endif
#include "freertos_app.h"
#include <cstdio>
#include <mutex>

namespace {
std::mutex g_geocode_snapshot_mtx;
}

void GeoCodeSearchRuntime::EnterDemo() {
    std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
    snapshot_.keyword.clear();
    snapshot_.city.clear();
    snapshot_.results.clear();
    snapshot_.selected_index = -1;
    snapshot_.list_hint.clear();
    snapshot_.searching = false;
}

void GeoCodeSearchRuntime::RunGeoCodeSearch() {
#if ENABLE_MAPSDK
    std::string keyword;
    std::string city;
    {
        std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
        keyword = snapshot_.keyword;
        city = snapshot_.city;
    }

    if (keyword.empty()) {
        std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
        snapshot_.searching = false;
        snapshot_.results.clear();
        snapshot_.selected_index = -1;
        snapshot_.list_hint = "请输入地名";
        (void)PostMapRenderEvent();
        return;
    }

    {
        std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
        snapshot_.searching = true;
        snapshot_.results.clear();
        snapshot_.selected_index = -1;
        snapshot_.list_hint = "搜索中...";
    }
    (void)PostMapRenderEvent();

    fprintf(stderr, "[GeocodeSearch] [Geocode] 搜索中: %s city=%s\n", keyword.c_str(), city.c_str());

    using namespace baidu_search;
    GeoCodeSearchOption opt;
    opt.address = keyword;
    opt.city = city;

    SearchApi::GetInstance().GeoCodeSearch(opt,
        [this, keyword](void*, GeoCodeSearchResult* result, SEARCH_ERROR_CODE code, const std::string&) {
            std::vector<GeoCodeSearchResultItem> items;
            const int ec = static_cast<int>(code);
            if (result && ec == static_cast<int>(SEARCH_ERROR_CODE::NO_ERROR)) {
                GeoCodeSearchResultItem item;
                item.name = keyword;
                item.level = result->level;
                item.precise = result->precise;
                item.confidence = result->confidence;
                item.comprehension = result->comprehension;
                item.latitude = result->location.latitude;
                item.longitude = result->location.longitude;
                items.push_back(std::move(item));
            }
            EnqueueMainThreadMapWork([this, items, ec]() {
                ApplySearchResults(items, ec);
                (void)PostMapRenderEvent();
            });
        });
#else
    fprintf(stderr, "[GeocodeSearch] [Geocode] mapsdk 未启用\n");
    std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
    snapshot_.searching = false;
    snapshot_.list_hint = "mapsdk 未启用";
    (void)PostMapRenderEvent();
#endif
}

void GeoCodeSearchRuntime::ApplySearchResults(const std::vector<GeoCodeSearchResultItem>& items, int error_code) {
    std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
    snapshot_.searching = false;
    snapshot_.selected_index = -1;
    snapshot_.results = items;
    if (error_code != 0) {
        snapshot_.list_hint = "搜索失败 code=" + std::to_string(error_code);
        fprintf(stderr, "[GeocodeSearch] [Geocode] failed code=%d\n", error_code);
        return;
    }
    if (snapshot_.results.empty()) {
        snapshot_.list_hint = "未找到匹配地址";
        fprintf(stderr, "[GeocodeSearch] [Geocode] no results\n");
        return;
    }
    snapshot_.list_hint.clear();
    for (const auto& item : snapshot_.results) {
        fprintf(stderr, "[GeocodeSearch] %s precise=%d confidence=%d comprehension=%d (%.6f,%.6f) level=%s\n",
                item.name.c_str(), item.precise, item.confidence, item.comprehension,
                item.latitude, item.longitude, item.level.c_str());
    }
}

void GeoCodeSearchRuntime::SelectResult(int index) {
    GeoCodeSearchResultItem target;
    {
        std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
        if (index < 0 || index >= static_cast<int>(snapshot_.results.size())) {
            return;
        }
        snapshot_.selected_index = index;
        target = snapshot_.results[static_cast<size_t>(index)];
    }

    MapSetCenterPoint(target.longitude, target.latitude);
    MapSetZoomLevel(17.0f);
    fprintf(stderr, "[GeocodeSearch] 选中: %s zoom=17 center=%.6f,%.6f\n",
            target.name.c_str(), target.latitude, target.longitude);
    (void)PostMapRenderEvent();
}

GeoCodeSearchRuntimeSnapshot GeoCodeSearchRuntime::Snapshot() const {
    std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
    return snapshot_;
}

void GeoCodeSearchRuntime::SetKeyword(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
    snapshot_.keyword = s;
}

void GeoCodeSearchRuntime::SetCity(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_geocode_snapshot_mtx);
    snapshot_.city = s;
}
