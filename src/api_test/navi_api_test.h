#ifndef NAVI_API_TEST_H
#define NAVI_API_TEST_H

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <string>
#include <atomic>
#include <thread>
#include <vector>

#include "navi_api.h"
#include "test_common.h"

using namespace baidu::rtos_map::navi;
using namespace baidu::rtos_map::navi::location;

// ─────────────────────────────────────────────────────────────
//  Init：使用路线文件列表初始化导航
// ─────────────────────────────────────────────────────────────
static int test_MergedInit() {
    auto* navi = NaviApi::GetInstance();

    // 准备路线文件列表（3个拆分后的文件）
    // 注意：直接使用相对路径，SDK 内部会自动拼接 getAppCachePath()
    std::vector<std::string> route_files;
    route_files.push_back("routes_1.data");
    route_files.push_back("guidebook_route.data");

    LOG_FMT("测试多文件初始化: %zu 个路线文件", route_files.size());
    for (size_t i = 0; i < route_files.size(); i++) {
        LOG_FMT("route_files[%zu] = %s", i, route_files[i].c_str());
    }

    // 调用 Init
    Gate initGate;
    bool initSuccess = false;
    bool initOk = navi->Init(route_files, [&](bool success) {
        initSuccess = success;
        LOG_FMT("NaviApi::Init callback: success=%d", success);
        initGate.notify();
    });

    if (!initOk) {
        LOG_FMT("NaviApi::Init returned false");
        return 1;
    }
    // 等待回调
    if (!initGate.wait(5)) {
        LOG_FMT("Init callback timeout");
        return 1;
    }
    // 检查结果
    if (!initSuccess) {
        LOG_FMT("FAIL: Init callback returned false");
        return 1;
    }

    LOG_FMT("PASS");
    return 0;
}

// ─────────────────────────────────────────────────────────────
//  UpdateRoute：更新导航路线
// ─────────────────────────────────────────────────────────────
static int test_MergeUpdateRoute() {
    auto* navi = NaviApi::GetInstance();
    // 1. 先用单文件初始化
    std::vector<std::string> init_files;
    init_files.push_back(std::string(MAP_GUIDEBOOK_DATA));  // SDK 内部会拼接 cache 路径

    Gate initGate;
    bool initOk = navi->Init(init_files, [&](bool success) {
        LOG_FMT("NaviApi::Init callback: success=%d", success);
        initGate.notify();
    });

    if (!initOk) {
        LOG_FMT("Init returned false");
        return 1;
    }

    if (!initGate.wait(5)) {
        LOG_FMT("Init callback timeout");
        return 1;
    }

    // 2. 调用 UpdateRoute 更新为拆分后的 3 个文件
    std::vector<std::string> update_files;
    update_files.push_back("test_route_1.data");
    update_files.push_back("test_route_2.data");
    update_files.push_back("test_route_3.data");
    LOG_FMT("更新路线: %zu 个文件", update_files.size());

    Gate updateGate;
    bool updateSuccess = false;
    bool updateOk = navi->UpdateRoute(update_files, [&](bool success) {
        updateSuccess = success;
        LOG_FMT("NaviApi::UpdateRoute callback: success=%d", success);
        updateGate.notify();
    });

    if (!updateOk) {
        LOG_FMT("UpdateRoute returned false");
        return 1;
    }

    // 等待回调
    if (!updateGate.wait(5)) {
        LOG_FMT("UpdateRoute callback timeout");
        return 1;
    }
    // 检查结果
    if (!updateSuccess) {
        LOG_FMT("FAIL: UpdateRoute callback returned false");
        return 1;
    }
    LOG_FMT("PASS");
    return 0;
}

#endif // NAVI_API_TEST_H
