#pragma once

#include <string>
#include <vector>
#include "cJSON.h"

struct NaviPoint {
    double lng{0.0};
    double lat{0.0};
    double dir{0.0};
};

std::vector<NaviPoint> navi_simulation_data(const std::vector<std::string>& data_file_path);

