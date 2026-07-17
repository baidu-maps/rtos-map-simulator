#include "reverse_geocode_runtime.h"

#if ENABLE_MAPSDK
#include "search/common/search_error_code.h"
#include "search/search_api.h"
#endif

#include <algorithm>

namespace {
#if ENABLE_MAPSDK
void ReverseGeocodeCallback(void* search,
                            baidu_search::ReverseGeoCodeSearchResult* result,
                            baidu_search::SEARCH_ERROR_CODE error_code,
                            const std::string& json) {
    ReverseGeocodeRuntime::DispatchCallback(search, result, static_cast<int>(error_code), json);
}
#endif
} // namespace

ReverseGeocodeRuntime* ReverseGeocodeRuntime::active_instance_ = nullptr;

void ReverseGeocodeRuntime::EnterDemo() {
    std::lock_guard<std::mutex> lk(mu_);
    active_instance_ = this;
    snapshot_ = ReverseGeocodeRuntimeSnapshot{};
    snapshot_.status_text = "reverse geocode ready";
}

void ReverseGeocodeRuntime::RequestSearch(double latitude, double longitude) {
#if ENABLE_MAPSDK
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.requesting = true;
    snapshot_.status_text = "requesting reverse geocode...";
    snapshot_.response_body.clear();
    snapshot_.body_lines.clear();
    snapshot_.error_code = 0;

    baidu_search::ReverseGeoCodeSearchOption option;
    option.location = baidu_search::Coordinate(latitude, longitude);
    // option.radius = 1000;
    // option.extensionsRoad = false;
    // option.pageNum = 0;
    // option.pageSize = 10;
    // option.isLatestAdmin = false;

    baidu_search::SearchApi::GetInstance().ReverseGeoCodeSearch(option, ReverseGeocodeCallback);
#else
    (void)latitude;
    (void)longitude;
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.requesting = false;
    snapshot_.status_text = "mapsdk disabled";
#endif
}

ReverseGeocodeRuntimeSnapshot ReverseGeocodeRuntime::Snapshot() const {
    std::lock_guard<std::mutex> lk(mu_);
    return snapshot_;
}

void ReverseGeocodeRuntime::DispatchCallback(void* search,
                                             void* result,
                                             int error_code,
                                             const std::string& json) {
    if (!active_instance_) {
        return;
    }
    active_instance_->HandleCallback(search, result, error_code, json);
}

void ReverseGeocodeRuntime::HandleCallback(void* search,
                                                 void* result,
                                                 int error_code,
                                                 const std::string& json) {
    (void)search;
    (void)result;
    std::lock_guard<std::mutex> lk(mu_);
    snapshot_.requesting = false;
    snapshot_.error_code = error_code;
    snapshot_.response_body = json;
    snapshot_.body_lines = BuildBodyLines(json);
#if ENABLE_MAPSDK
    if (error_code == static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
        snapshot_.status_text = "reverse geocode ok";
    } else {
        snapshot_.status_text = "reverse geocode failed, code=" + std::to_string(error_code);
    }
#else
    snapshot_.status_text = "reverse geocode callback";
#endif
}

std::vector<std::string> ReverseGeocodeRuntime::BuildBodyLines(const std::string& body) {
    std::vector<std::string> lines;
    if (body.empty()) {
        lines.push_back("(empty body)");
        return lines;
    }

    std::size_t start = 0;
    while (start < body.size()) {
        std::size_t end = body.find('\n', start);
        if (end == std::string::npos) {
            end = body.size();
        }
        std::string line = body.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            lines.push_back(" ");
        } else {
            constexpr std::size_t kWrapWidth = 58;
            for (std::size_t i = 0; i < line.size(); i += kWrapWidth) {
                lines.push_back(line.substr(i, kWrapWidth));
            }
        }
        start = end + 1;
    }
    if (lines.empty()) {
        lines.push_back("(empty body)");
    }
    return lines;
}
