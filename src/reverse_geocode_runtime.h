#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

struct ReverseGeocodeRuntimeSnapshot {
    std::string status_text{"reverse geocode idle"};
    std::string response_body;
    std::vector<std::string> body_lines;
    int error_code{0};
    bool requesting{false};
};

class ReverseGeocodeRuntime {
public:
    void EnterDemo();
    void RequestSearch(double latitude, double longitude);
    ReverseGeocodeRuntimeSnapshot Snapshot() const;

    static void DispatchCallback(void* search, void* result, int error_code, const std::string& json);

private:
    void HandleCallback(void* search, void* result, int error_code, const std::string& json);
    static std::vector<std::string> BuildBodyLines(const std::string& body);

    mutable std::mutex mu_;
    ReverseGeocodeRuntimeSnapshot snapshot_{};
    static ReverseGeocodeRuntime* active_instance_;
};
