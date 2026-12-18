#include "base/ThreadPlatformUtil.h"
#include "device/DevicePlatformUtil.h"
#include "location/LocationPlatformUtil.h"
#include "compass/CompassPlatformUtil.h"

#include <chrono>
#include <thread>

namespace thread_platform_util {
void delay(uint32_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}
void yield() {
    std::this_thread::yield();
}
}

namespace device_platform_util {

int getDeviceInfo(CVDeviceInfo& info) {
    info.brand = "Host";
#ifdef _WIN32
    info.model = "Windows";
    info.osType = "WinNT";
    info.osVersionName = "host-windows";
#else
    info.model = "macOS";
    info.osType = "Darwin";
    info.osVersionName = "host";
#endif
    info.language = "zh-CN";
    return DEVICE_CALL_SUCC;
}

int getDeviceId(std::string& deviceId) { deviceId = "host-device-id"; return DEVICE_CALL_SUCC; }
int getUserId(std::string& userId) { userId = "host-user-id"; return DEVICE_CALL_SUCC; }
int getAdvertisingId(std::string& advertisingId) { advertisingId = "host-ad-id"; return DEVICE_CALL_SUCC; }
int getSerial(std::string& serial) { serial = "host-serial"; return DEVICE_CALL_SUCC; }
int getMac(std::string& mac) { mac = "00:00:00:00:00:00"; return DEVICE_CALL_SUCC; }
int getDeviceICCID(std::string& iccid) { iccid = "host-iccid"; return DEVICE_CALL_SUCC; }
int getTotalStorage(int* out) { *out = 64 * 1024; return DEVICE_CALL_SUCC; }
int getAvailableStorage(int* out) { *out = 32 * 1024; return DEVICE_CALL_SUCC; }
int getCpuInfo(std::string& cpuInfo) { cpuInfo = "host-cpu"; return DEVICE_CALL_SUCC; }

}

namespace location_platform_util {
static LocationDataCallback g_location_cb;
int subscribeLocation(LocationDataCallback callback, void*) {
    g_location_cb = callback;
    return LOCATION_CALL_SUCC;
}
int unsubscribeLocation(LocationDataCallback) {
    g_location_cb = nullptr;
    return LOCATION_CALL_SUCC;
}
int requestLocation(LocationDataCallback callback) {
    if (!callback) {
        return LOCATION_CALL_FAIL;
    }
    LocationData data{116.404, 39.915, 10.0f, 0.0, 0.0f, 0.0f, 0};
    callback(data);
    return LOCATION_CALL_SUCC;
}
}

namespace compass_platform_util {
static CompassDataCallback g_compass_cb;
int subscribeCompass(CompassDataCallback callback, void*) {
    g_compass_cb = callback;
    return COMPASS_CALL_SUCC;
}
int unsubscribeCompass(CompassDataCallback) {
    g_compass_cb = nullptr;
    return COMPASS_CALL_SUCC;
}
int requestCompass(CompassDataCallback callback) {
    if (!callback) {
        return COMPASS_CALL_FAIL;
    }
    callback(0, 1);
    return COMPASS_CALL_SUCC;
}
}
