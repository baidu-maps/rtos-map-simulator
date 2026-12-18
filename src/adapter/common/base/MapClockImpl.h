#pragma once
#include <cstdint>
#include "ClockCommonInterface.h"

class MapClockImpl : public ClockCommonInterface {
public:
    MapClockImpl() = default;
    ~MapClockImpl() override = default;

    uint64_t getMillisecond() override;
};
