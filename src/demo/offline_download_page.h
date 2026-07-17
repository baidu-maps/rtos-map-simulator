#pragma once

#include "offline_runtime.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

struct OfflineDownloadAction {
    enum class Type {
        NONE = 0,
        REFRESH,
        DOWNLOAD,
        DELETE_CITY_PACKAGE,
        FOCUS_SEARCH_INPUT,
        CONFIRM_SEARCH,
        SWITCH_TO_DOWNLOADED_LIST,
        SWITCH_TO_ALL_LIST,
    };
    Type type{Type::NONE};
    std::string city_name;
};

enum class OfflineCityListMode {
    ALL = 0,
    DOWNLOADED = 1,
};

struct OfflineDownloadPageUiState {
    std::string search_input_text;
    bool search_input_focused{false};
    bool show_no_match_tip{false};
    OfflineCityListMode city_list_mode{OfflineCityListMode::ALL};
};

void RenderOfflineDownloadPage(SDL_Renderer* renderer,
                               TTF_Font* font,
                               int width,
                               int height,
                               const OfflineRuntimeSnapshot& snapshot,
                               int scroll_index,
                               const OfflineDownloadPageUiState& ui_state);

OfflineDownloadAction HandleOfflineDownloadClick(int x,
                                                 int y,
                                                 int width,
                                                 int height,
                                                 const OfflineRuntimeSnapshot& snapshot,
                                                 int scroll_index,
                                                 const OfflineDownloadPageUiState& ui_state);

int UpdateOfflineDownloadScroll(int mouse_x,
                                int mouse_y,
                                int wheel_y,
                                int current_scroll,
                                int city_count,
                                int width,
                                int height);
