#pragma once

#include "geocode_search_runtime.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

enum class GeocodeSearchInputField {
    NONE = 0,
    KEYWORD = 1,
    CITY = 2,
};

struct GeocodeSearchPageAction {
    enum class Type {
        NONE = 0,
        FOCUS_FIELD = 1,
        RUN_SEARCH = 2,
        SELECT_RESULT = 3,
    };
    Type type{Type::NONE};
    GeocodeSearchInputField focused_field{GeocodeSearchInputField::NONE};
    int selected_index{-1};
};

struct GeocodeSearchPageUiState {
    GeocodeSearchInputField focused_field{GeocodeSearchInputField::NONE};
    int list_scroll_index{0};
};

void RenderGeocodeSearchPage(SDL_Renderer* renderer,
                             TTF_Font* font,
                             int width,
                             int height,
                             const GeoCodeSearchRuntimeSnapshot& snapshot,
                             const GeocodeSearchPageUiState& ui_state);

GeocodeSearchPageAction HandleGeocodeSearchPageClick(int x, int y, int width, int height,
                                                     const GeoCodeSearchRuntimeSnapshot& snapshot,
                                                     GeocodeSearchPageUiState& ui_state);

int UpdateGeocodeSearchListScroll(int mouse_x,
                                  int mouse_y,
                                  int wheel_y,
                                  int scroll_index,
                                  int item_count,
                                  int panel_x,
                                  int panel_width,
                                  int panel_height);
