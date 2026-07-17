#include "poi_search_runtime.h"

#if ENABLE_MAPSDK
#include "search/search_api.h"
#endif
#include "freertos_app.h"
#include <cstdio>
#include <mutex>

namespace {
std::mutex g_poi_snapshot_mtx;
}

void PoiSearchRuntime::EnterDemo() {
    std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
    snapshot_.poi_keyword = "地铁站";
    snapshot_.results.clear();
    snapshot_.selected_index = -1;
    snapshot_.list_hint.clear();
    snapshot_.searching = false;
}

void PoiSearchRuntime::RunPoiNearbySearch() {
#if ENABLE_MAPSDK
    std::string keyword;
    std::string center;
    std::string radius_str;
    {
        std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
        keyword = snapshot_.poi_keyword;
        center = snapshot_.poi_center;
        radius_str = snapshot_.poi_radius;
        snapshot_.searching = true;
        snapshot_.results.clear();
        snapshot_.selected_index = -1;
        snapshot_.list_hint = "搜索中...";
    }
    (void)PostMapRenderEvent();

    double lat = 0.0, lng = 0.0;
    if (std::sscanf(center.c_str(), "%lf,%lf", &lat, &lng) != 2) {
        fprintf(stderr, "[PoiSearch] [POI错误] 中心点格式: lat,lng\n");
        std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
        snapshot_.searching = false;
        snapshot_.list_hint = "中心点格式错误";
        (void)PostMapRenderEvent();
        return;
    }
    int radius = 1000;
    std::sscanf(radius_str.c_str(), "%d", &radius);

    fprintf(stderr, "[PoiSearch] [POI] 搜索中: %s\n", keyword.c_str());

    using namespace baidu_search;
    PoiNearbySearchOption opt;
    opt.keywords = {keyword};
    opt.location = Coordinate(lat, lng);
    opt.radius = radius;
    opt.scope = POI_SEARCH_SCOPE_TYPE::DETAIL_INFORMATION;
    opt.pageSize = 10;

    SearchApi::GetInstance().PoiNearbySearch(opt,
        [this](void*, PoiSearchResult* result, SEARCH_ERROR_CODE code, const std::string&) {
            std::vector<PoiSearchResultItem> items;
            const int ec = static_cast<int>(code);
            if (result && ec == static_cast<int>(SEARCH_ERROR_CODE::NO_ERROR)) {
                items.reserve(result->poiInfoList.size());
                for (const auto& poi : result->poiInfoList) {
                    PoiSearchResultItem item;
                    item.name = poi.name;
                    item.latitude = poi.pt.latitude;
                    item.longitude = poi.pt.longitude;
                    if (poi.hasDetailInfo && poi.detailInfo.distance > 0) {
                        item.distance_m = poi.detailInfo.distance;
                    } else {
                        item.distance_m = poi.distance;
                    }
                    items.push_back(std::move(item));
                }
            }
            EnqueueMainThreadMapWork([this, items, ec]() {
                ApplySearchResults(items, ec);
                (void)PostMapRenderEvent();
            });
        });
#else
    fprintf(stderr, "[PoiSearch] [POI] mapsdk 未启用\n");
    std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
    snapshot_.searching = false;
    snapshot_.list_hint = "mapsdk 未启用";
    (void)PostMapRenderEvent();
#endif
}

void PoiSearchRuntime::ApplySearchResults(const std::vector<PoiSearchResultItem>& items, int error_code) {
    std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
    snapshot_.searching = false;
    snapshot_.selected_index = -1;
    snapshot_.results = items;
    if (error_code != 0) {
        snapshot_.list_hint = "搜索失败 code=" + std::to_string(error_code);
        fprintf(stderr, "[PoiSearch] [POI] failed code=%d\n", error_code);
        return;
    }
    if (snapshot_.results.empty()) {
        snapshot_.list_hint = "无结果";
        fprintf(stderr, "[PoiSearch] [POI] no results\n");
        return;
    }
    snapshot_.list_hint.clear();
    fprintf(stderr, "[PoiSearch] [POI] count=%zu\n", snapshot_.results.size());
    for (size_t i = 0; i < snapshot_.results.size(); ++i) {
        const auto& item = snapshot_.results[i];
        fprintf(stderr, "[PoiSearch]   %zu. %s %dm (%.6f,%.6f)\n",
                i + 1, item.name.c_str(), item.distance_m, item.latitude, item.longitude);
    }
}

void PoiSearchRuntime::SelectResult(int index) {
    PoiSearchResultItem target;
    {
        std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
        if (index < 0 || index >= static_cast<int>(snapshot_.results.size())) {
            return;
        }
        snapshot_.selected_index = index;
        target = snapshot_.results[static_cast<size_t>(index)];
    }

    MapSetCenterPoint(target.longitude, target.latitude);
    MapSetZoomLevel(17.0f);
    fprintf(stderr, "[PoiSearch] 选中: %s zoom=17 center=%.6f,%.6f distance=%dm\n",
            target.name.c_str(), target.latitude, target.longitude, target.distance_m);
    (void)PostMapRenderEvent();
}

PoiSearchRuntimeSnapshot PoiSearchRuntime::Snapshot() const {
    std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
    return snapshot_;
}

void PoiSearchRuntime::SetPoiKeyword(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
    snapshot_.poi_keyword = s;
}

void PoiSearchRuntime::SetPoiCenter(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
    snapshot_.poi_center = s;
}

void PoiSearchRuntime::SetPoiRadius(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_poi_snapshot_mtx);
    snapshot_.poi_radius = s;
}
