#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include <iostream>
#include "app_config.h"
#include "auth_license_api.h"
#include "base/app.h"
#include "api_test/search_api_test.h"
#include "api_test/offline_api_test.h"
#include "api_test/navi_api_test.h"

// 轻量版 EnqueueMainThreadMapWork：headless 测试中网络回调在调用线程直接同步执行，
// 满足 mapsdk_network_stub.cpp 的链接依赖，使 Gate::wait() 能直接收到回调。
void EnqueueMainThreadMapWork(std::function<void()> fn) {
    if (fn) fn();
}

using namespace baidu_search;
using namespace baidu::rtos_map;
using namespace baidu::rtos_map::utils;

// ─────────────────────────────────────────────────────────────
//  鉴权（License + Authenticate）
// ─────────────────────────────────────────────────────────────
static bool do_auth() {
    baidu::rtos_map::base::app::setPackageName(MAPSDK_PACKAGE_NAME);

    baidu::rtos_map::auth::AuthLicenseApi* auth = baidu::rtos_map::auth::AuthLicenseApi::GetInstance();
    auth->SetAk(MAPSDK_AK);

    Gate gate{};
    bool ok = false;

    auth->RequestLicense([&](baidu::rtos_map::license::LicenseErrorCode code) {
        const int ec = static_cast<int>(code);
        if (ec != 0) {
            LOG_FMT("RequestLicense failed: %d", ec);
            gate.notify();
            return;
        }
        LOG_FMT("license ok, authenticating...");

        auth->Authenticate([&](baidu::rtos_map::auth::MapAuthErrorCode authCode) {
            const int ac = static_cast<int>(authCode);
            if (ac != 0) {
                LOG_FMT("Authenticate failed: %d", ac);
            } else {
                LOG_FMT("ok  token=%s", auth->GetToken().c_str());
                ok = true;
            }
            gate.notify();
        }); });

    if (!gate.wait(10))
    {
        LOG_FMT("timeout");
    }
    return ok;
}

static int test_PoiCitySearch_Batch() {
    struct TestCase {
        std::string keyword{}; // 必须，构成quey参数  必须
        std::string city{};    // 北京、131（北京的code）、全国 必选
        int pageIndex = 0;
        int pageSize = 0;        // 默认为10条记录，最大返回20条。
        bool isCityLimit = false;    // 为true时，仅返回city对应区域内数据
    };

    std::vector<TestCase> test_cases = {
        {"百度大厦", "北京市", 0, 10, false},
        {"百度大厦", "131",0, 9, false},
        {"百度大厦", "131",0, 8, true},
        {"玄武湖", "131",0, 7, false},
        {"玄武湖", "南京市",0, 6, false},
        {"玄武湖", "315",0, 5, true},
        {"玄武湖", "315",0, 4, false},
        {"ATM", "131",0, 3, false},
        {"美食", "315",0, 3, false},
        {"公交站", "131",0, 3, false},
        {"地铁站", "315",0, 3, false},
        {"酒吧", "131",0, 3, false},
        {"健身房", "315",0, 3, false},
        {"奶茶店", "131",0, 3, false},
        {"咖啡店", "315",0, 3, false},
        {"景区", "131",0, 3, false},
        {"公园", "315",0, 6, false},
        {"KTV", "131",0, 6, false},
        {"游泳馆", "315",0, 6, false},
        {"牛new", "315",0, 5, false},
        {"牛new", "332",0, 5, false},
    };

    LOG_FMT("===== 开始批量测试 PoiCitySearch（共 %zu 个用例） =====", test_cases.size());

    int success_count = 0;
    int fail_count = 0;

    for (size_t i = 0; i < test_cases.size(); ++i) {
        const auto& tc = test_cases[i];
        LOG_FMT("[Test %02zu] keyword=%s, city_id=%s, pageIndex=%d, pageSize=%d, isCityLimit=%d",
                i + 1, tc.keyword.c_str(), tc.city.c_str(),
                tc.pageIndex, tc.pageSize,
                tc.isCityLimit);

        int result = test_PoiCitySearch(tc.keyword, tc.city, tc.pageIndex, tc.pageSize, tc.isCityLimit);
        if (result == 0) {
            success_count++;
            LOG_FMT("[Test %02zu] 成功", i + 1);
        } else {
            fail_count++;
            LOG_FMT("[Test %02zu] 失败 (result=%d)", i + 1, result);
        }
    }

    LOG_FMT("===== 批量测试完成 =====");
    LOG_FMT("成功: %d, 失败: %d", success_count, fail_count);
    return fail_count == 0 ? 0 : 1;
}

static int test_PoiNearbySearch_Batch() {
    struct TestCase {
        std::vector<std::string> keywords{}; // 必须，构成quey参数  必须
        double lat = 0.0;    // 纬度
        double lon = 0.0;    // 经度
        int radius = 0;
        bool isRadiusLimit = false;    // 为true时，仅返回radius对应区域内数据
    };

    std::vector<TestCase> test_cases = {
        {{"KFC", "奶茶"}, 39.992492, 116.338288, 500, false},
        {{"KFC", "奶茶"}, 39.992492, 116.338288, 500, true},
        {{"健身房"}, 39.908074500, 116.397571, 1000, false},
        {{"蜜雪冰城", "瑞幸咖啡"}, 40.107428, 116.31458, 700, false}, //单个搜索都有答案，合在一起就没有答案了
        {{"药店", "诊所", "医院"}, 40.107428, 116.31458, 700, false}
    };

    LOG_FMT("===== 开始批量测试 PoiNearbySearch（共 %zu 个用例） =====", test_cases.size());

    int success_count = 0;
    int fail_count = 0;

    for (size_t i = 0; i < test_cases.size(); ++i) {
        const auto& tc = test_cases[i];
        LOG_FMT("[Test %02zu] keyword=%s, lat=%f, lon=%f, radius=%d, isRadiusLimit=%d",
                i + 1, tc.keywords[0].c_str(), tc.lat, tc.lon, tc.radius, tc.isRadiusLimit);

        int result = test_PoiNearbySearch(tc.keywords, tc.lat, tc.lon, tc.radius, tc.isRadiusLimit);
        if (result == 0) {
            success_count++;
            LOG_FMT("[Test %02zu] 成功", i + 1);
        } else {
            fail_count++;
            LOG_FMT("[Test %02zu] 失败 (result=%d)", i + 1, result);
        }
    }

    LOG_FMT("===== 批量测试完成 =====");
    LOG_FMT("成功: %d, 失败: %d", success_count, fail_count);
    return fail_count == 0 ? 0 : 1;
}

// ─────────────────────────────────────────────────────────────
//  POI 矩形范围搜索（批量测试）
// ─────────────────────────────────────────────────────────────
static int test_PoiBoundSearch_Batch() {
    struct TestCase {
        std::vector<std::string> keywords{};
        double lat1 = 0.0;
        double lon1 = 0.0;
        double lat2 = 0.0;
        double lon2 = 0.0;
    };

    std::vector<TestCase> test_cases = {
        {{"银行", "ATM"}, 39.880719, 116.293966, 39.884679, 116.299106},
        {{"餐厅", "美食"}, 39.900, 116.390, 39.920, 116.420},
        {{"超市", "便利店"}, 39.915, 116.404, 39.925, 116.414},
        {{"加油站", "停车场"}, 39.880, 116.300, 39.890, 116.310},
        {{"酒店", "民宿"}, 39.950, 116.380, 39.960, 116.390},
        {{"银行", "ATM", "汉巴味德"}, 39.880719, 116.293966,  39.884679, 116.299106}
    };

    LOG_FMT("===== 开始批量测试 PoiBoundSearch（共 %zu 个用例） =====", test_cases.size());

    int success_count = 0;
    int fail_count = 0;

    for (size_t i = 0; i < test_cases.size(); ++i) {
        const auto& tc = test_cases[i];
        LOG_FMT("[Test %02zu] keyword=%s, bound=(%.6f,%.6f)-(%.6f,%.6f)",
                i + 1, tc.keywords[0].c_str(),
                tc.lat1, tc.lon1, tc.lat2, tc.lon2);

        int result = test_PoiBoundSearch(tc.keywords, tc.lat1, tc.lon1, tc.lat2, tc.lon2);
        if (i == 0 && result == 1) {
            success_count++;
            LOG_FMT("[Test %02zu] 成功 符合预期", i + 1);
        } else if (result == 0) {
            success_count++;
            LOG_FMT("[Test %02zu] 成功", i + 1);
        } else {
            fail_count++;
            LOG_FMT("[Test %02zu] 失败 (result=%d)", i + 1, result);
        }
    }

    LOG_FMT("===== 批量测试完成 =====");
    LOG_FMT("成功: %d, 失败: %d", success_count, fail_count);
    return fail_count == 0 ? 0 : 1;
}

// ─────────────────────────────────────────────────────────────
//  POI 详情搜索（批量测试）
// ─────────────────────────────────────────────────────────────
static int test_PoiDetailSearch_Batch() {
    struct TestCase {
        std::vector<std::string> poiUIDs{};
        int scope = 0;  // 1=基础信息, 2=详情信息
    };

    std::vector<TestCase> test_cases = {
        {{"3ffd3cc61b239e63f503b8d3", "45bcd5b5c8c244009a68b484"}, 1}, // 玄武湖 + 南京城墙台城景区
        {{"e8aaa60afba1bedeb04c4964"}, 1}, // 牛New寿喜烧(雨花万象天地店)
        {{"7f3b208e3ef1b4caadb22a93"}, 2}, // 牛New寿喜烧(金茂览秀城店)
        {{"7f3b208e3ef1b4caadb22a93", "e8aaa60afba1bedeb04c4964"}, 2}
    };

    LOG_FMT("===== 开始批量测试 PoiDetailSearch（共 %zu 个用例） =====", test_cases.size());

    int success_count = 0;
    int fail_count = 0;

    for (size_t i = 0; i < test_cases.size(); ++i) {
        const auto& tc = test_cases[i];
        LOG_FMT("[Test %02zu] poiUIDs count=%zu, scope=%d",
                i + 1, tc.poiUIDs.size(), tc.scope);

        int result = test_PoiDetailSearch(tc.poiUIDs, tc.scope);
        if (result == 0) {
            success_count++;
            LOG_FMT("[Test %02zu] 成功", i + 1);
        } else {
            fail_count++;
            LOG_FMT("[Test %02zu] 失败 (result=%d)", i + 1, result);
        }
    }

    LOG_FMT("===== 批量测试完成 =====");
    LOG_FMT("成功: %d, 失败: %d", success_count, fail_count);
    return fail_count == 0 ? 0 : 1;
}

int main() {
    LOG_FMT("===== mapsdk API test =====");

    if (!do_auth()) {
        LOG_FMT("auth failed, abort");
        return 1;
    }

    struct TestStats {
        int called = 0;
        int success = 0;
        int failed = 0;
        std::vector<std::string> failed_names;
    } stats{};

    auto run_test = [&stats](const char* name, auto&& fn) {
        ++stats.called;
        LOG_FMT("[api_test][call %d] begin %s", stats.called, name);
        const int ret = fn();
        if (ret == 0) {
            ++stats.success;
            LOG_FMT("[api_test][call %d] success %s", stats.called, name);
        } else {
            ++stats.failed;
            stats.failed_names.emplace_back(name);
            LOG_FMT("[api_test][call %d] failed %s ret=%d", stats.called, name, ret);
        }
        return ret;
    };

    // RequestVersion：拉取离线包版本号 + 可下载城市列表
    run_test("test_RequestVersion", [] { return test_RequestVersion(); });

    // 查询已下载城市列表
    run_test("test_OfflineGetDownloadedCityList", [] { return test_OfflineGetDownloadedCityList(); });

    // 按城市名批量查询离线信息（需先 RequestVersion 拿到可下载列表）
    run_test("test_OfflineGetOfflineCityInfo", [] { return test_OfflineGetOfflineCityInfo({"北京市", "上海市", "湖州市"}); });


    // POI 搜索接口测试 
    run_test("test_PoiCitySearch_Batch", [] { return test_PoiCitySearch_Batch(); });     // 城市 POI 搜索 目前接口有问题，会失败
    run_test("test_PoiNearbySearch_Batch", [] { return test_PoiNearbySearch_Batch(); }); // 周边 POI 搜索
    run_test("test_PoiBoundSearch_Batch", [] { return test_PoiBoundSearch_Batch(); });   // 矩形 POI 搜索
    run_test("test_PoiDetailSearch_Batch", [] { return test_PoiDetailSearch_Batch(); }); // 详情 POI 搜索

    // RouteSearch 测试
    run_test("test_RouteSimpleWalkingSearch", [] { return test_RouteSimpleWalkingSearch(); }); // 没问题
    run_test("test_RouteSimpleRidingSearch", [] { return test_RouteSimpleRidingSearch(); }); // 没问题
    run_test("test_RouteSimpleTransitSearch", [] { return 
        test_RouteSimpleTransitSearch(Coordinate(39.992492, 116.338288), Coordinate(39.908074, 116.397571), "北京", 3); }); // 目前接口解析就是会失败

    run_test("test_RouteWalkingSearch", [] { return test_RouteWalkingSearch(); });
    run_test("test_RouteRidingSearch", [] { return test_RouteRidingSearch(); });
    run_test("test_RouteTransitSearch", [] { return test_RouteTransitSearch(); });

    run_test("test_GeoCodeSearch", [] { return test_GeoCodeSearch(); });
    run_test("test_ReverseGeoCodeSearch", [] { return test_ReverseGeoCodeSearch(); });
    run_test("test_DistrictSearch", [] { return test_DistrictSearch(); });
    run_test("test_SuggestionSearch", [] { return test_SuggestionSearch(); });
    run_test("test_WeatherSearch", [] { return test_WeatherSearch(); });
    run_test("test_POI2BuslineSearch", [] { return test_POI2BuslineSearch("871路", "北京"); }); //公交路线的测试


    // GuideBook 测试
    run_test("test_GuideBookListSearch", [] { return test_GuideBookListSearch(113, 113, 0, 10, 4000); });
    run_test("test_GuideBookListSearch_Batch", [] { return test_GuideBookListSearch_Batch(); });

    // WalkPlan 测试
    run_test("test_RouteWalkPlanSearch", [] { return test_RouteWalkPlanSearch(Coordinate(40.133937, 116.29665), 5); });

    // Navi 测试
    // MergedInit 测试
    run_test("test_RouteWalkPlanSearch", [] { return test_RouteWalkPlanSearch(Coordinate(40.133937, 116.29665), 5); });
    run_test("test_RouteSimpleWalkingSearch", [] { return test_RouteSimpleWalkingSearch(); });
    run_test("test_MergedInit", [] { return test_MergedInit(); });

    LOG_FMT("[api_test][summary] called=%d success=%d failed=%d", stats.called, stats.success, stats.failed);
    if (!stats.failed_names.empty()) {
        LOG_FMT("[api_test][failed_names] count=%zu", stats.failed_names.size());
        for (size_t i = 0; i < stats.failed_names.size(); ++i) {
            LOG_FMT("[api_test][failed_names][%zu] %s", i + 1, stats.failed_names[i].c_str());
        }
    }
    LOG_FMT("===== done =====");
    return stats.failed == 0 ? 0 : 1;
}
