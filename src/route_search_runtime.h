#pragma once

#include <string>

struct RouteSearchRuntimeSnapshot {
    std::string route_from{"34.144360,108.995497"};
    std::string route_to{"34.144045,108.993789"};
    std::string ride_route_from{"39.915,116.404"};
    std::string ride_route_to{"39.995,116.503"};
    std::string transit_city{"北京"};
    std::string transit_route_from{"39.921933,116.488962"};
    std::string transit_route_to{"39.99466,116.502966"};
    std::string moto_route_from{"40.059492,116.318242"};
    std::string moto_route_to{"39.990444,116.488557"};
    bool route_dashed{false};  // 路线样式：false=实线（默认），true=虚线
};

class RouteSearchRuntime {
public:
    void EnterDemo();
    void RunRouteWalkingSearch();
    void RunRouteRidingSearch();
    void RunRouteTransitSearch();
    void RunRouteMotorcycleSearch();
    RouteSearchRuntimeSnapshot Snapshot() const;

    void SetRouteFrom(const std::string& s);
    void SetRouteTo(const std::string& s);
    void SetRideRouteFrom(const std::string& s);
    void SetRideRouteTo(const std::string& s);
    void SetTransitCity(const std::string& s);
    void SetTransitRouteFrom(const std::string& s);
    void SetTransitRouteTo(const std::string& s);
    void SetMotoRouteFrom(const std::string& s);
    void SetMotoRouteTo(const std::string& s);
    void SetRouteDashed(bool dashed);

private:
    // 把当前实线/虚线选择应用到导航预览路线上
    void ApplyRouteLineStyle();

    RouteSearchRuntimeSnapshot snapshot_;
    int nav_polyline_id_{-1};
    int nav_layer_id_{-1};
};
