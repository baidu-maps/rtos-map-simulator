#pragma once

#include <mutex>
#include <string>
#include <vector>

struct RouteTileRuntimeSnapshot {
    std::string route_path;
    std::string status_text{"route tile idle"};
    int progress_percent{0};
    bool is_completed{false};
    int success_count{0};
    int failure_count{0};
    int total_count{0};
    int completed_count{0};
    std::vector<std::string> log_lines;
};

class RouteTileRuntime {
public:
    void EnterDemo();
    void SetRoutePath(const std::string& route_path);
    bool StartDownload();
    bool CancelDownload();
    bool DeleteRouteData();
    RouteTileRuntimeSnapshot Snapshot() const;

private:
    void AppendLogLocked(const std::string& line);

    mutable std::mutex mu_;
    RouteTileRuntimeSnapshot snapshot_;
};
