#include "demo/route_search_page.h"

namespace {

constexpr int kMargin = 10;
constexpr int kLabelW = 60;
constexpr int kInputH = 24;
constexpr int kInputGap = 6;
constexpr int kRowStep = kInputH + kInputGap;
constexpr int kBtnH = 24;

constexpr int kTitleY = 4;
constexpr int kRouteSectionY = kTitleY + 30;
constexpr int kRouteFromY = kRouteSectionY + 26;
constexpr int kRouteToY = kRouteFromY + kRowStep;
constexpr int kRouteBtnY = kRouteToY + kRowStep;

constexpr int kRideSectionY = kRouteBtnY + kBtnH + 6;
constexpr int kRideFromY = kRideSectionY + 26;
constexpr int kRideToY = kRideFromY + kRowStep;
constexpr int kRideBtnY = kRideToY + kRowStep;

constexpr int kTransitSectionY = kRideBtnY + kBtnH + 6;
constexpr int kTransitCityY = kTransitSectionY + 26;
constexpr int kTransitFromY = kTransitCityY + kRowStep;
constexpr int kTransitToY = kTransitFromY + kRowStep;
constexpr int kTransitBtnY = kTransitToY + kRowStep;

void DrawText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text,
              int x, int y, SDL_Color color) {
    if (!renderer || !font || text.empty()) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) { SDL_FreeSurface(surf); return; }
    SDL_Rect dst{x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

bool InRect(int x, int y, const SDL_Rect& r) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

SDL_Rect FullInputBox(int row_y, int width) {
    const int x = kMargin + kLabelW + 4;
    return SDL_Rect{x, row_y, width - x - kMargin, kInputH};
}

SDL_Rect RouteBtnRect() {
    return SDL_Rect{kMargin, kRouteBtnY, 100, kBtnH};
}

SDL_Rect RideBtnRect() {
    return SDL_Rect{kMargin, kRideBtnY, 100, kBtnH};
}

SDL_Rect TransitBtnRect() {
    return SDL_Rect{kMargin, kTransitBtnY, 100, kBtnH};
}

void DrawInputField(SDL_Renderer* renderer, TTF_Font* font, const SDL_Rect& rect,
                    const std::string& value, const std::string& placeholder, bool focused) {
    SDL_Color bg = focused ? SDL_Color{200, 225, 255, 255} : SDL_Color{245, 245, 248, 255};
    SDL_SetRenderDrawColor(renderer, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(renderer, &rect);
    SDL_Color border = focused ? SDL_Color{60, 130, 220, 255} : SDL_Color{180, 184, 192, 255};
    SDL_SetRenderDrawColor(renderer, border.r, border.g, border.b, 255);
    SDL_RenderDrawRect(renderer, &rect);
    if (value.empty()) {
        DrawText(renderer, font, placeholder, rect.x + 5, rect.y + 4, SDL_Color{160, 160, 165, 255});
    } else {
        DrawText(renderer, font, value, rect.x + 5, rect.y + 4, SDL_Color{20, 20, 20, 255});
    }
}

void DrawSectionHeader(SDL_Renderer* renderer, TTF_Font* font,
                       const std::string& label, int y, int width) {
    DrawText(renderer, font, label, kMargin, y, SDL_Color{55, 100, 200, 255});
    int text_end = kMargin + static_cast<int>(label.size()) * 10 + 4;
    SDL_SetRenderDrawColor(renderer, 180, 200, 230, 255);
    SDL_RenderDrawLine(renderer, text_end, y + 9, width - kMargin, y + 9);
}

} // namespace

void RenderRouteSearchPage(SDL_Renderer* renderer,
                           TTF_Font* font,
                           int width,
                           int height,
                           const RouteSearchRuntimeSnapshot& snapshot,
                           const RouteSearchPageUiState& ui_state) {
    if (!renderer) return;

    SDL_Rect bg{0, 0, width, height};
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    SDL_RenderFillRect(renderer, &bg);

    DrawText(renderer, font, "RouteSearch Demo", kMargin, kTitleY, SDL_Color{30, 30, 30, 255});

    DrawSectionHeader(renderer, font, "步行路线规划预览", kRouteSectionY, width);

    DrawText(renderer, font, "起  点", kMargin, kRouteFromY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kRouteFromY, width),
                   snapshot.route_from, "lat,lng (空=地图中心)",
                   ui_state.focused_field == RouteSearchInputField::ROUTE_FROM);

    DrawText(renderer, font, "终  点", kMargin, kRouteToY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kRouteToY, width),
                   snapshot.route_to, "lat,lng",
                   ui_state.focused_field == RouteSearchInputField::ROUTE_TO);

    SDL_Rect route_btn = RouteBtnRect();
    SDL_SetRenderDrawColor(renderer, 38, 112, 220, 255);
    SDL_RenderFillRect(renderer, &route_btn);
    DrawText(renderer, font, "显示结果", route_btn.x + 10, route_btn.y + 2, SDL_Color{255, 255, 255, 255});

    DrawSectionHeader(renderer, font, "骑行路线规划预览", kRideSectionY, width);

    DrawText(renderer, font, "起  点", kMargin, kRideFromY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kRideFromY, width),
                   snapshot.ride_route_from, "lat,lng (空=地图中心)",
                   ui_state.focused_field == RouteSearchInputField::RIDE_ROUTE_FROM);

    DrawText(renderer, font, "终  点", kMargin, kRideToY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kRideToY, width),
                   snapshot.ride_route_to, "lat,lng",
                   ui_state.focused_field == RouteSearchInputField::RIDE_ROUTE_TO);

    SDL_Rect ride_btn = RideBtnRect();
    SDL_SetRenderDrawColor(renderer, 180, 90, 30, 255);
    SDL_RenderFillRect(renderer, &ride_btn);
    DrawText(renderer, font, "显示结果", ride_btn.x + 10, ride_btn.y + 2, SDL_Color{255, 255, 255, 255});

    DrawSectionHeader(renderer, font, "公交路线规划", kTransitSectionY, width);

    DrawText(renderer, font, "城  市", kMargin, kTransitCityY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kTransitCityY, width),
                   snapshot.transit_city, "城市名",
                   ui_state.focused_field == RouteSearchInputField::TRANSIT_CITY);

    DrawText(renderer, font, "起  点", kMargin, kTransitFromY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kTransitFromY, width),
                   snapshot.transit_route_from, "lat,lng (空=地图中心)",
                   ui_state.focused_field == RouteSearchInputField::TRANSIT_ROUTE_FROM);

    DrawText(renderer, font, "终  点", kMargin, kTransitToY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kTransitToY, width),
                   snapshot.transit_route_to, "lat,lng",
                   ui_state.focused_field == RouteSearchInputField::TRANSIT_ROUTE_TO);

    SDL_Rect transit_btn = TransitBtnRect();
    SDL_SetRenderDrawColor(renderer, 40, 150, 90, 255);
    SDL_RenderFillRect(renderer, &transit_btn);
    DrawText(renderer, font, "发起请求", transit_btn.x + 10, transit_btn.y + 2, SDL_Color{255, 255, 255, 255});
}

RouteSearchPageAction HandleRouteSearchPageClick(int x, int y, int width, int /*height*/,
                                                 const RouteSearchRuntimeSnapshot& /*snapshot*/,
                                                 RouteSearchPageUiState& ui_state) {
    RouteSearchPageAction action;

    if (InRect(x, y, FullInputBox(kRouteFromY, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = RouteSearchInputField::ROUTE_FROM;
    } else if (InRect(x, y, FullInputBox(kRouteToY, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = RouteSearchInputField::ROUTE_TO;
    } else if (InRect(x, y, RouteBtnRect())) {
        action.type = RouteSearchPageAction::Type::RUN_ROUTE;
    } else if (InRect(x, y, FullInputBox(kRideFromY, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = RouteSearchInputField::RIDE_ROUTE_FROM;
    } else if (InRect(x, y, FullInputBox(kRideToY, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = RouteSearchInputField::RIDE_ROUTE_TO;
    } else if (InRect(x, y, RideBtnRect())) {
        action.type = RouteSearchPageAction::Type::RUN_RIDE_ROUTE;
    } else if (InRect(x, y, FullInputBox(kTransitCityY, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = RouteSearchInputField::TRANSIT_CITY;
    } else if (InRect(x, y, FullInputBox(kTransitFromY, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = RouteSearchInputField::TRANSIT_ROUTE_FROM;
    } else if (InRect(x, y, FullInputBox(kTransitToY, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = RouteSearchInputField::TRANSIT_ROUTE_TO;
    } else if (InRect(x, y, TransitBtnRect())) {
        action.type = RouteSearchPageAction::Type::RUN_TRANSIT_ROUTE;
    } else {
        ui_state.focused_field = RouteSearchInputField::NONE;
    }

    if (action.type == RouteSearchPageAction::Type::FOCUS_FIELD) {
        ui_state.focused_field = action.focused_field;
    } else if (action.type == RouteSearchPageAction::Type::RUN_ROUTE ||
               action.type == RouteSearchPageAction::Type::RUN_RIDE_ROUTE ||
               action.type == RouteSearchPageAction::Type::RUN_TRANSIT_ROUTE) {
        ui_state.focused_field = RouteSearchInputField::NONE;
    }

    return action;
}
