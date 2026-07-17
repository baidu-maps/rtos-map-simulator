#pragma once

#include "poi_search_runtime.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

enum class PoiSearchInputField {
    NONE = 0,
    POI_KEYWORD = 1,
    POI_CENTER = 2,
    POI_RADIUS = 3,
};

struct PoiSearchPageAction {
    enum class Type {
        NONE = 0,
        FOCUS_FIELD = 1,
        RUN_POI = 2,
        SELECT_RESULT = 3,
    };
    Type type{Type::NONE};
    PoiSearchInputField focused_field{PoiSearchInputField::NONE};
    int selected_index{-1};
};

struct PoiSearchPageUiState {
    PoiSearchInputField focused_field{PoiSearchInputField::NONE};
    int list_scroll_index{0};
};

void RenderPoiSearchPage(SDL_Renderer* renderer,
                         TTF_Font* font,
                         int width,
                         int height,
                         const PoiSearchRuntimeSnapshot& snapshot,
                         const PoiSearchPageUiState& ui_state);

PoiSearchPageAction HandlePoiSearchPageClick(int x, int y, int width, int height,
                                             const PoiSearchRuntimeSnapshot& snapshot,
                                             PoiSearchPageUiState& ui_state);

int UpdatePoiSearchListScroll(int mouse_x,
                              int mouse_y,
                              int wheel_y,
                              int scroll_index,
                              int item_count,
                              int panel_x,
                              int panel_width,
                              int panel_height);
