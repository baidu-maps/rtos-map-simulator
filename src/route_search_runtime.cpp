#include "route_search_runtime.h"

#if ENABLE_MAPSDK
#include "search/search_api.h"
#include "base/base_api.h"
#include "v_config.h"
#include "navi/navi_api.h"
#include "view/map_view_api.h"
#endif
#include "freertos_app.h"
#include "route_navi_demo.h"
#include <cstdio>
#include <vector>

void RouteSearchRuntime::EnterDemo() {
    // 重新进入 demo 时地图会重建，旧的 polyline id 失效
    nav_polyline_id_ = -1;
    nav_layer_id_ = -1;
}

void RouteSearchRuntime::RunRouteWalkingSearch() {
#if ENABLE_MAPSDK
    std::string from_str = snapshot_.route_from;
    std::string to_str = snapshot_.route_to;
    auto fill_plan_node = [](baidu_search::PlanNode& node, const std::string& input) {
        double lat = 0.0, lng = 0.0;
        if (std::sscanf(input.c_str(), "%lf,%lf", &lat, &lng) == 2) {
            node.pt = baidu_search::Coordinate(lat, lng);
        } else {
            node.name = input;
        }
    };

    StopRouteNaviDemo();    // 地图重建前移除红绿灯图层、作废回放
    if (!MapEnsureReinitialized()) {
        fprintf(stderr, "[RouteSearch] demo failed: map reinit failed\n");
        return;
    }
    if (!MapEnsureDemoOverlayLayerAndPolyline()) {
        fprintf(stderr, "[RouteSearch] demo failed: createLayer/CreatePolyline failed\n");
        return;
    }
    const std::string cache_base = baidu::rtos_map::base::BaseApi::GetInstance()->GetAppCachePath();
    if (cache_base.empty()) {
        fprintf(stderr, "[RouteSearch] demo failed: empty app cache path\n");
        return;
    }

    fprintf(stderr, "[RouteSearch] [步行] 规划中: %s -> %s\n", from_str.c_str(), to_str.c_str());
    using namespace baidu_search;
    WalkingSearchOption opt;
    fill_plan_node(opt.from, from_str);
    fill_plan_node(opt.to, to_str);
    opt.resultNum = 3;

    SearchApi::GetInstance().RouteSimpleWalkingSearch(opt,
        [this](void*, WalkingSearchResult* result, SEARCH_ERROR_CODE code, const std::string&) {
            (void)result;
            const int ec = static_cast<int>(code);
            EnqueueMainThreadMapWork([this, ec]() {
                if (!IsMapReady()) {
                    return;
                }
                if (ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
                    fprintf(stderr, "[RouteSearch] walking route failed: error %d\n", ec);
                    (void)PostMapRenderEvent();
                    return;
                }
                const bool navi_ok = baidu::rtos_map::navi::NaviApi::GetInstance()->Init(
                    std::string(MAP_ROUTES_DATA_1),
                    [this](bool init_success) {
                        if (!IsMapReady()) {
                            return;
                        }
                        if (!init_success) {
                            fprintf(stderr, "[RouteSearch] walking route (navi preview): NaviApi::Init failed\n");
                        } else {
                            EnqueueMainThreadMapWork([this]() {
                                if (!IsMapReady()) return;
                                baidu::rtos_map::navi::NaviOverlayHandles navi_overlays;
                                baidu::rtos_map::navi::NaviApi::GetInstance()->InitNaviView(GetActiveMapHandle(), navi_overlays);
                                nav_polyline_id_ = navi_overlays.polylineId;
                                nav_layer_id_ = navi_overlays.layerId;
                                ApplyRouteLineStyle();
                                PrepareRouteNaviDemo(RouteNaviKind::WALKING);
                                (void)PostMapRenderEvent();
                            });
                            fprintf(stderr, "[RouteSearch] demo ok: walking route navi preview\n");
                        }
                        (void)PostMapRenderEvent();
                    });
                if (!navi_ok) {
                    fprintf(stderr, "[RouteSearch] walking route (navi preview): NaviApi::Init rejected\n");
                    (void)PostMapRenderEvent();
                }
            });
        });
#else
    fprintf(stderr, "[RouteSearch] [步行] mapsdk 未启用\n");
#endif
}

void RouteSearchRuntime::RunRouteRidingSearch() {
#if ENABLE_MAPSDK
    std::string from_str = snapshot_.ride_route_from;
    std::string to_str = snapshot_.ride_route_to;
    auto fill_plan_node = [](baidu_search::PlanNode& node, const std::string& input) {
        double lat = 0.0, lng = 0.0;
        if (std::sscanf(input.c_str(), "%lf,%lf", &lat, &lng) == 2) {
            node.pt = baidu_search::Coordinate(lat, lng);
        } else {
            node.name = input;
        }
    };

    StopRouteNaviDemo();    // 地图重建前移除红绿灯图层、作废回放
    if (!MapEnsureReinitialized()) {
        fprintf(stderr, "[RouteSearch] demo failed: map reinit failed\n");
        return;
    }
    if (!MapEnsureDemoOverlayLayerAndPolyline()) {
        fprintf(stderr, "[RouteSearch] demo failed: createLayer/CreatePolyline failed\n");
        return;
    }
    const std::string cache_base = baidu::rtos_map::base::BaseApi::GetInstance()->GetAppCachePath();
    if (cache_base.empty()) {
        fprintf(stderr, "[RouteSearch] demo failed: empty app cache path\n");
        return;
    }

    fprintf(stderr, "[RouteSearch] [骑行] 规划中: %s -> %s\n", from_str.c_str(), to_str.c_str());
    using namespace baidu_search;
    RidingSearchOption opt;
    fill_plan_node(opt.from, from_str);
    fill_plan_node(opt.to, to_str);
    opt.resultNum = 3;

    SearchApi::GetInstance().RouteSimpleRidingSearch(opt,
        [this](void*, RidingSearchResult* result, SEARCH_ERROR_CODE code, const std::string&) {
            (void)result;
            const int ec = static_cast<int>(code);
            EnqueueMainThreadMapWork([this, ec]() {
                if (!IsMapReady()) {
                    return;
                }
                if (ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
                    fprintf(stderr, "[RouteSearch] riding route failed: error %d\n", ec);
                    (void)PostMapRenderEvent();
                    return;
                }
                const bool navi_ok = baidu::rtos_map::navi::NaviApi::GetInstance()->Init(
                    std::string(MAP_ROUTES_DATA_1),
                    [this](bool init_success) {
                        if (!IsMapReady()) {
                            return;
                        }
                        if (!init_success) {
                            fprintf(stderr, "[RouteSearch] riding route (navi preview): NaviApi::Init failed\n");
                        } else {
                            EnqueueMainThreadMapWork([this]() {
                                if (!IsMapReady()) return;
                                baidu::rtos_map::navi::NaviOverlayHandles navi_overlays;
                                baidu::rtos_map::navi::NaviApi::GetInstance()->InitNaviView(GetActiveMapHandle(), navi_overlays);
                                nav_polyline_id_ = navi_overlays.polylineId;
                                nav_layer_id_ = navi_overlays.layerId;
                                ApplyRouteLineStyle();
                                PrepareRouteNaviDemo(RouteNaviKind::RIDING);
                                (void)PostMapRenderEvent();
                            });
                            fprintf(stderr, "[RouteSearch] demo ok: riding route navi preview\n");
                        }
                        (void)PostMapRenderEvent();
                    });
                if (!navi_ok) {
                    fprintf(stderr, "[RouteSearch] riding route (navi preview): NaviApi::Init rejected\n");
                    (void)PostMapRenderEvent();
                }
            });
        });
#else
    fprintf(stderr, "[RouteSearch] [骑行] mapsdk 未启用\n");
#endif
}

void RouteSearchRuntime::RunRouteMotorcycleSearch() {
#if ENABLE_MAPSDK
    std::string from_str = snapshot_.moto_route_from;
    std::string to_str = snapshot_.moto_route_to;
    auto fill_plan_node = [](baidu_search::PlanNode& node, const std::string& input) {
        double lat = 0.0, lng = 0.0;
        if (std::sscanf(input.c_str(), "%lf,%lf", &lat, &lng) == 2) {
            node.pt = baidu_search::Coordinate(lat, lng);
        } else {
            node.name = input;
        }
    };

    StopRouteNaviDemo();    // 地图重建前移除红绿灯图层、作废回放
    if (!MapEnsureReinitialized()) {
        fprintf(stderr, "[RouteSearch] demo failed: map reinit failed\n");
        return;
    }
    if (!MapEnsureDemoOverlayLayerAndPolyline()) {
        fprintf(stderr, "[RouteSearch] demo failed: createLayer/CreatePolyline failed\n");
        return;
    }
    const std::string cache_base = baidu::rtos_map::base::BaseApi::GetInstance()->GetAppCachePath();
    if (cache_base.empty()) {
        fprintf(stderr, "[RouteSearch] demo failed: empty app cache path\n");
        return;
    }

    fprintf(stderr, "[RouteSearch] [摩托] 规划中: %s -> %s\n", from_str.c_str(), to_str.c_str());
    using namespace baidu_search;
    MotorcycleSearchOption opt;
    fill_plan_node(opt.from, from_str);
    fill_plan_node(opt.to, to_str);
    opt.resultNum = 3;

    SearchApi::GetInstance().RouteSimpleMotorcycleSearch(opt,
        [this](void*, MotorcycleSearchResult* result, SEARCH_ERROR_CODE code, const std::string&) {
            (void)result;
            const int ec = static_cast<int>(code);
            EnqueueMainThreadMapWork([this, ec]() {
                if (!IsMapReady()) {
                    return;
                }
                if (ec != static_cast<int>(baidu_search::SEARCH_ERROR_CODE::NO_ERROR)) {
                    fprintf(stderr, "[RouteSearch] motorcycle route failed: error %d\n", ec);
                    (void)PostMapRenderEvent();
                    return;
                }
                const bool navi_ok = baidu::rtos_map::navi::NaviApi::GetInstance()->Init(
                    std::string(MAP_ROUTES_DATA_1),
                    [this](bool init_success) {
                        if (!IsMapReady()) {
                            return;
                        }
                        if (!init_success) {
                            fprintf(stderr, "[RouteSearch] motorcycle route (navi preview): NaviApi::Init failed\n");
                        } else {
                            EnqueueMainThreadMapWork([this]() {
                                if (!IsMapReady()) return;
                                baidu::rtos_map::navi::NaviOverlayHandles navi_overlays;
                                baidu::rtos_map::navi::NaviApi::GetInstance()->InitNaviView(GetActiveMapHandle(), navi_overlays);
                                nav_polyline_id_ = navi_overlays.polylineId;
                                nav_layer_id_ = navi_overlays.layerId;
                                ApplyRouteLineStyle();
                                PrepareRouteNaviDemo(RouteNaviKind::MOTORCYCLE);
                                (void)PostMapRenderEvent();
                            });
                            fprintf(stderr, "[RouteSearch] demo ok: motorcycle route navi preview\n");
                        }
                        (void)PostMapRenderEvent();
                    });
                if (!navi_ok) {
                    fprintf(stderr, "[RouteSearch] motorcycle route (navi preview): NaviApi::Init rejected\n");
                    (void)PostMapRenderEvent();
                }
            });
        });
#else
    fprintf(stderr, "[RouteSearch] [摩托] mapsdk 未启用\n");
#endif
}

void RouteSearchRuntime::RunRouteTransitSearch() {
#if ENABLE_MAPSDK
    std::string city_str = snapshot_.transit_city;
    std::string from_str = snapshot_.transit_route_from;
    std::string to_str = snapshot_.transit_route_to;
    auto fill_plan_node = [&city_str](baidu_search::PlanNode& node, const std::string& input) {
        double lat = 0.0, lng = 0.0;
        if (std::sscanf(input.c_str(), "%lf,%lf", &lat, &lng) == 2) {
            node.pt = baidu_search::Coordinate(lat, lng);
        } else {
            node.name = input;
        }
        if (!city_str.empty()) {
            node.cityName = city_str;
        }
    };

    fprintf(stderr, "[RouteSearch] [公交] 规划中: %s -> %s (城市: %s)\n",
            from_str.c_str(), to_str.c_str(), city_str.c_str());
    using namespace baidu_search;
    TransitSearchOption opt;
    opt.city = city_str;
    fill_plan_node(opt.from, from_str);
    fill_plan_node(opt.to, to_str);

    SearchApi::GetInstance().RouteSimpleTransitSearch(opt,
        [](void*, TransitSearchResult* result, SEARCH_ERROR_CODE code, const std::string& json) {
            const int ec = static_cast<int>(code);
            if (ec != static_cast<int>(SEARCH_ERROR_CODE::NO_ERROR)) {
                fprintf(stderr, "[RouteSearch] transit route failed: error %d\n", ec);
                return;
            }
            const size_t route_count = result ? result->routes.size() : 0;
            fprintf(stderr, "[RouteSearch] transit route ok: routes=%zu json_len=%zu\n",
                    route_count, json.size());
        });
#else
    fprintf(stderr, "[RouteSearch] [公交] mapsdk 未启用\n");
#endif
}

RouteSearchRuntimeSnapshot RouteSearchRuntime::Snapshot() const {
    return snapshot_;
}

void RouteSearchRuntime::SetRouteFrom(const std::string& s) {
    snapshot_.route_from = s;
}

void RouteSearchRuntime::SetRouteTo(const std::string& s) {
    snapshot_.route_to = s;
}

void RouteSearchRuntime::SetRideRouteFrom(const std::string& s) {
    snapshot_.ride_route_from = s;
}

void RouteSearchRuntime::SetRideRouteTo(const std::string& s) {
    snapshot_.ride_route_to = s;
}

void RouteSearchRuntime::SetTransitCity(const std::string& s) {
    snapshot_.transit_city = s;
}

void RouteSearchRuntime::SetTransitRouteFrom(const std::string& s) {
    snapshot_.transit_route_from = s;
}

void RouteSearchRuntime::SetTransitRouteTo(const std::string& s) {
    snapshot_.transit_route_to = s;
}

void RouteSearchRuntime::SetMotoRouteFrom(const std::string& s) {
    snapshot_.moto_route_from = s;
}

void RouteSearchRuntime::SetMotoRouteTo(const std::string& s) {
    snapshot_.moto_route_to = s;
}

void RouteSearchRuntime::SetRouteDashed(bool dashed) {
    if (snapshot_.route_dashed == dashed) return;
    snapshot_.route_dashed = dashed;
#if ENABLE_MAPSDK
    // 已有显示中的路线则立即切换样式
    EnqueueMainThreadMapWork([this]() {
        if (!IsMapReady()) return;
        ApplyRouteLineStyle();
        (void)PostMapRenderEvent();
    });
#endif
}

void RouteSearchRuntime::ApplyRouteLineStyle() {
#if ENABLE_MAPSDK
    if (nav_polyline_id_ < 0) return;
    // 导航线宽 12、round 线帽会向两端各延伸半个线宽，间隙需大于线宽才能看出断开
    static const std::vector<float> kDashSegments{24.0f, 24.0f};
    const std::vector<float> segments = snapshot_.route_dashed ? kDashSegments : std::vector<float>{};
    baidu::rtos_map::view::MapViewApi::setPolylineLineDash(GetActiveMapHandle(), nav_polyline_id_, segments);
    // overlay 属性变更后需刷新所在图层，渲染数据才会重新生成
    if (nav_layer_id_ >= 0) {
        baidu::rtos_map::view::MapViewApi::updateLayer(GetActiveMapHandle(), nav_layer_id_);
    }
    fprintf(stderr, "[RouteSearch] route line style: %s\n", snapshot_.route_dashed ? "dashed" : "solid");
#endif
}
