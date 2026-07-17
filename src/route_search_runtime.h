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
};

class RouteSearchRuntime {
public:
    void EnterDemo();
    void RunRouteWalkingSearch();
    void RunRouteRidingSearch();
    void RunRouteTransitSearch();
    RouteSearchRuntimeSnapshot Snapshot() const;

    void SetRouteFrom(const std::string& s);
    void SetRouteTo(const std::string& s);
    void SetRideRouteFrom(const std::string& s);
    void SetRideRouteTo(const std::string& s);
    void SetTransitCity(const std::string& s);
    void SetTransitRouteFrom(const std::string& s);
    void SetTransitRouteTo(const std::string& s);

private:
    RouteSearchRuntimeSnapshot snapshot_;
};
