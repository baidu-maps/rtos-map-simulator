#include "base/MapClockImpl.h"
#include "simulator_map_adapter.h"

uint64_t MapClockImpl::getMillisecond() {
    return static_cast<uint64_t>(simulator_map_timestamps());
}
