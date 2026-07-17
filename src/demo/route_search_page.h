#pragma once

#include "route_search_runtime.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

enum class RouteSearchInputField {
    NONE = 0,
    ROUTE_FROM = 1,
    ROUTE_TO = 2,
    RIDE_ROUTE_FROM = 3,
    RIDE_ROUTE_TO = 4,
    TRANSIT_CITY = 5,
    TRANSIT_ROUTE_FROM = 6,
    TRANSIT_ROUTE_TO = 7,
};

struct RouteSearchPageAction {
    enum class Type {
        NONE = 0,
        FOCUS_FIELD = 1,
        RUN_ROUTE = 2,
        RUN_RIDE_ROUTE = 3,
        RUN_TRANSIT_ROUTE = 4,
    };
    Type type{Type::NONE};
    RouteSearchInputField focused_field{RouteSearchInputField::NONE};
};

struct RouteSearchPageUiState {
    RouteSearchInputField focused_field{RouteSearchInputField::NONE};
};

void RenderRouteSearchPage(SDL_Renderer* renderer,
                           TTF_Font* font,
                           int width,
                           int height,
                           const RouteSearchRuntimeSnapshot& snapshot,
                           const RouteSearchPageUiState& ui_state);

RouteSearchPageAction HandleRouteSearchPageClick(int x, int y, int width, int height,
                                                 const RouteSearchRuntimeSnapshot& snapshot,
                                                 RouteSearchPageUiState& ui_state);
