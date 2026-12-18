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
    MOTO_ROUTE_FROM = 8,
    MOTO_ROUTE_TO = 9,
};

struct RouteSearchPageAction {
    enum class Type {
        NONE = 0,
        FOCUS_FIELD = 1,
        RUN_ROUTE = 2,
        RUN_RIDE_ROUTE = 3,
        RUN_TRANSIT_ROUTE = 4,
        RUN_MOTO_ROUTE = 5,
        SELECT_MODE = 6,
        SELECT_LINE_STYLE = 7,
    };
    Type type{Type::NONE};
    RouteSearchInputField focused_field{RouteSearchInputField::NONE};
    int selected_mode{0};
    bool dashed{false};  // SELECT_LINE_STYLE 时有效：true=虚线，false=实线
};

// 右侧面板一次只显示一种出行方式，通过顶部标签切换，避免内容超出面板高度被截断
enum class RouteSearchMode {
    WALKING = 0,
    RIDING = 1,
    TRANSIT = 2,
    MOTORCYCLE = 3,
};

struct RouteSearchPageUiState {
    RouteSearchInputField focused_field{RouteSearchInputField::NONE};
    RouteSearchMode active_mode{RouteSearchMode::WALKING};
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
