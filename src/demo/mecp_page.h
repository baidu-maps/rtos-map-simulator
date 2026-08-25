#pragma once

#include "../mecp_runtime.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

// ---- input field enum ----
enum class MecpInputField {
    NONE = 0,
    LAT,
    LNG,
    DOWNLOAD_RADIUS,
    RECOGNIZE_LAT,
    RECOGNIZE_LNG,
    RECOGNIZE_RADIUS,
    RECOGNIZE_POI_RADIUS,
    REQUEST_KEY,
};

// ---- action ----
struct MecpAction {
    enum class Type {
        NONE = 0,
        INIT,
        UNINIT,
        REQUEST_DATA,
        UPDATE_CONFIG,
        RECOGNIZE,
        QUERY_DATA,
        DELETE_SELECTED,
        FOCUS_INPUT,
        SELECT_DATASET,
        SCROLL_LOG,
        CYCLE_DOWNLOAD_COORD_TYPE,
    };
    Type type{Type::NONE};
    MecpInputField focus_field{MecpInputField::NONE};
    int select_index{-1};
    int scroll_delta{0};
    bool toggle_only{false};  // true=checkbox toggle only, false=apply
};

// ---- persistent UI state ----
struct MecpPageUiState {
    // download data inputs
    std::string lat_text{"39.915"};
    std::string lng_text{"116.404"};
    int coord_type{2};     // 0=WGS84 1=GCJ02 2=BD09LL
    int place_type{13};    // 13=WATER (default, currently supported)
    std::string download_radius_text{"0"};  // 0=使用 SDK 默认值；仅 WATER 类型有效
    // update config
    bool encrypt_enable{false};
    // 32字节 ASCII 自定义 key，留空时 SDK 使用内置默认 key
    std::string key_text{""};
    // recognize inputs
    std::string rec_lat_text{"39.915"};
    std::string rec_lng_text{"116.404"};
    int rec_coord_type{2};
    int rec_place_type{13};
    std::string rec_radius_text{"200"};
    std::string rec_poi_radius_text{"500"};
    // focused input
    MecpInputField focused_field{MecpInputField::NONE};
    // log scroll
    int log_scroll_index{0};
    // dataset list scroll
    int dataset_scroll_index{0};
    // whole-page vertical scroll (pixels)
    int page_scroll_offset{0};
};

void RenderMecpPage(SDL_Renderer* renderer,
                    TTF_Font* font,
                    int width,
                    int height,
                    const MecpRuntimeSnapshot& snapshot,
                    const MecpPageUiState& ui_state);

MecpAction HandleMecpClick(int x, int y,
                            int width, int height,
                            const MecpRuntimeSnapshot& snapshot,
                            const MecpPageUiState& ui_state);
bool HandleMecpTextInput(const char* text, MecpPageUiState& ui_state);
bool HandleMecpBackspace(MecpPageUiState& ui_state);

int UpdateMecpLogScroll(int mouse_x, int mouse_y, int wheel_y,
                        int current_scroll, int line_count,
                        int width, int height);
int UpdateMecpDatasetScroll(int mouse_x, int mouse_y, int wheel_y,
                             int current_scroll, int dataset_count,
                             int width, int height);
// Returns the new page_scroll_offset (clamped).
int UpdateMecpPageScroll(int wheel_y, int current_offset, int content_height, int view_height);
