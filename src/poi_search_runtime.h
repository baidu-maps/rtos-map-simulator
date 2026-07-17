#pragma once

#include <string>
#include <vector>

struct PoiSearchResultItem {
    std::string name;
    int distance_m{0};
    double latitude{0.0};
    double longitude{0.0};
};

struct PoiSearchRuntimeSnapshot {
    std::string poi_keyword{"地铁站"};
    std::string poi_center{"39.916,116.404"};
    std::string poi_radius{"1000"};
    std::vector<PoiSearchResultItem> results;
    int selected_index{-1};
    std::string list_hint;
    bool searching{false};
};

class PoiSearchRuntime {
public:
    void EnterDemo();
    void RunPoiNearbySearch();
    void SelectResult(int index);
    PoiSearchRuntimeSnapshot Snapshot() const;

    void SetPoiKeyword(const std::string& s);
    void SetPoiCenter(const std::string& s);
    void SetPoiRadius(const std::string& s);

private:
    void ApplySearchResults(const std::vector<PoiSearchResultItem>& items, int error_code);

    PoiSearchRuntimeSnapshot snapshot_;
};
