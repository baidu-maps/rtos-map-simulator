#pragma once

#include "route_tile_runtime.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

struct RouteTileDownloadAction {
    enum class Type {
        NONE = 0,
        FOCUS_PATH,
        DOWNLOAD,
        CANCEL,
        DELETE_ROUTE,
    };
    Type type{Type::NONE};
};

struct RouteTileDownloadUiState {
    bool path_input_focused{false};
    bool replace_on_next_input{false};
    std::string path_before_edit;
    int log_scroll_index{0};
};

void RenderRouteTileDownloadPage(SDL_Renderer* renderer,
                                 TTF_Font* font,
                                 int width,
                                 int height,
                                 const RouteTileRuntimeSnapshot& snapshot,
                                 RouteTileDownloadUiState& ui_state);

RouteTileDownloadAction HandleRouteTileDownloadClick(int x,
                                                     int y,
                                                     int width,
                                                     int height,
                                                     const RouteTileRuntimeSnapshot& snapshot,
                                                     RouteTileDownloadUiState& ui_state);

int UpdateRouteTileDownloadScroll(int mouse_x,
                                  int mouse_y,
                                  int wheel_y,
                                  int current_scroll,
                                  int log_count,
                                  int width,
                                  int height);

bool HandleRouteTileDownloadTextInput(const char* text,
                                      RouteTileRuntimeSnapshot& snapshot,
                                      RouteTileDownloadUiState& ui_state);
bool HandleRouteTileDownloadBackspace(RouteTileRuntimeSnapshot& snapshot);
