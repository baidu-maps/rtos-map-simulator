#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include "cJSON.h"
#include "base/latlng_util.h"
#include <re2/re2.h>

using namespace baidu_search;
using namespace baidu::rtos_map;
using namespace baidu::rtos_map::utils;

// ─────────────────────────────────────────────────────────────
//  工具
// ─────────────────────────────────────────────────────────────

#define LOG_FMT(fmt, ...) std::printf("[%s] " fmt "\n", __func__, ##__VA_ARGS__)

static std::string ll_to_mcString(double lon, double lat) {
    VDPOINT mc = geo::LatLngUtil::BD09ToBDMercator(geo::LatLngUtil::GCJ02ToBD09(lon, lat));
    return std::to_string(mc.x) + "," + std::to_string(mc.y);
}

static std::string ll_to_mc_x_string(double lon, double lat) {
    VDPOINT mc = geo::LatLngUtil::BD09ToBDMercator(geo::LatLngUtil::GCJ02ToBD09(lon, lat));
    return std::to_string(mc.x);
}

static std::string ll_to_mc_y_string(double lon, double lat) {
    VDPOINT mc = geo::LatLngUtil::BD09ToBDMercator(geo::LatLngUtil::GCJ02ToBD09(lon, lat));
    return std::to_string(mc.y);
}

double ll_to_mc_x_Double(double lon, double lat) {
    VDPOINT mc = geo::LatLngUtil::BD09ToBDMercator(geo::LatLngUtil::GCJ02ToBD09(lon, lat));
    return mc.x;
}

double ll_to_mc_y_Double(double lon, double lat) {
    VDPOINT mc = geo::LatLngUtil::BD09ToBDMercator(geo::LatLngUtil::GCJ02ToBD09(lon, lat));
    LOG_FMT("mc.x = %f", mc.x);
    return mc.y;
}

bool is_transit_name_valid(const std::string& str) {
    std::string routeName;
    std::string startStation;
    std::string endStation;

    static const re2::RE2 subwayPattern(R"(^地铁([^路（()）]+)(?:\(|（)([^-（）()]+)-([^-（）()]+)(?:\)|）)$)");
    static const re2::RE2 busPattern(R"(^([a-zA-Z0-9]+路)(?:\(|（)([^-（）()]+)-([^-（）()]+)(?:\)|）)$)");

    if (re2::RE2::FullMatch(str, subwayPattern, &routeName, &startStation, &endStation)) {
        LOG_FMT("routeName: %s, startStation: %s, endStation: %s", routeName.c_str(), startStation.c_str(), endStation.c_str());
        return true;
    } 
    else if (re2::RE2::FullMatch(str, busPattern, &routeName, &startStation, &endStation)) {
        LOG_FMT("routeName: %s, startStation: %s, endStation: %s", routeName.c_str(), startStation.c_str(), endStation.c_str());
        return true;
    } 
    return false;
}

// 阻塞等待单次异步回调，超时默认 10 秒
struct Gate {
    std::mutex mtx;
    std::condition_variable cv;
    bool done{false};

    void notify() {
        std::lock_guard<std::mutex> lk(mtx);
        done = true;
        cv.notify_all();
    }
    bool wait(int timeout_sec = 10) {
        std::unique_lock<std::mutex> lk(mtx);
        cv.wait_for(lk, std::chrono::seconds(timeout_sec), [this] { return done; });
        return done;
    }
};

static void PrintPrettyJson(const std::string& json) {
    cJSON *parsed = cJSON_Parse(json.c_str());
    if (!parsed) {
        LOG_FMT("rawJson(parse failed)=%s", json.c_str());
        return;
    }

    LOG_FMT("json size: %zu bytes", json.size());
    char *pretty = cJSON_Print(parsed);
    if (pretty) {
        LOG_FMT("rawJson=\n%s", pretty);
        std::free(pretty);
    } else {
        LOG_FMT("rawJson=(pretty print failed)");
    }
    cJSON_Delete(parsed);
}

#endif // TEST_COMMON_H
