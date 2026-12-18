#pragma once

#include <string>
#include <vector>

struct GeoCodeSearchResultItem {
    std::string name;
    std::string level;
    int precise{0};
    int confidence{0};
    int comprehension{0};
    double latitude{0.0};
    double longitude{0.0};
};

struct GeoCodeSearchRuntimeSnapshot {
    std::string keyword;
    std::string city;
    std::vector<GeoCodeSearchResultItem> results;
    int selected_index{-1};
    std::string list_hint;
    bool searching{false};
};

class GeoCodeSearchRuntime {
public:
    void EnterDemo();
    void RunGeoCodeSearch();
    void SelectResult(int index);
    GeoCodeSearchRuntimeSnapshot Snapshot() const;

    void SetKeyword(const std::string& s);
    void SetCity(const std::string& s);

private:
    void ApplySearchResults(const std::vector<GeoCodeSearchResultItem>& items, int error_code);

    GeoCodeSearchRuntimeSnapshot snapshot_;
};
