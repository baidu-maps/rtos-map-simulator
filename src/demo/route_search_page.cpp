#include "demo/route_search_page.h"

namespace {

constexpr int kMargin = 10;
constexpr int kLabelW = 60;
constexpr int kInputH = 24;
constexpr int kInputGap = 6;
constexpr int kRowStep = kInputH + kInputGap;
constexpr int kBtnH = 24;

constexpr int kTitleY = 4;
constexpr int kTabsY = kTitleY + 26;
constexpr int kTabH = 26;
constexpr int kTabGap = 4;
constexpr int kBodyTop = kTabsY + kTabH + 12;

// 当前出行方式的区块布局（公交多一个“城市”输入行）
struct ModeLayout {
    int header;
    int city;   // -1 表示无
    int from;
    int to;
    int btn;
    bool hasCity;
};

ModeLayout LayoutForMode(RouteSearchMode mode) {
    ModeLayout l{};
    l.header = kBodyTop;
    if (mode == RouteSearchMode::TRANSIT) {
        l.hasCity = true;
        l.city = kBodyTop + 26;
        l.from = l.city + kRowStep;
        l.to = l.from + kRowStep;
        l.btn = l.to + kRowStep;
    } else {
        l.hasCity = false;
        l.city = -1;
        l.from = kBodyTop + 26;
        l.to = l.from + kRowStep;
        l.btn = l.to + kRowStep;
    }
    return l;
}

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

SDL_Rect TabRect(int index, int width) {
    const int usable = width - 2 * kMargin;
    const int tab_w = usable / 4;
    return SDL_Rect{kMargin + index * tab_w, kTabsY, tab_w - kTabGap, kTabH};
}

SDL_Rect MainBtnRect(int btn_y) {
    return SDL_Rect{kMargin, btn_y, 100, kBtnH};
}

// “显示结果”按钮下方的路线样式选择：0=实线，1=虚线
constexpr int kStyleBtnW = 60;
constexpr int kStyleBtnGap = 6;

int LineStyleRowY(int btn_y) {
    return btn_y + kBtnH + kInputGap;
}

SDL_Rect LineStyleBtnRect(int index, int btn_y) {
    const int x = kMargin + kLabelW + 4 + index * (kStyleBtnW + kStyleBtnGap);
    return SDL_Rect{x, LineStyleRowY(btn_y), kStyleBtnW, kBtnH};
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

    const char* tab_labels[4] = {"步行", "骑行", "公交", "摩托"};
    for (int i = 0; i < 4; ++i) {
        SDL_Rect tab = TabRect(i, width);
        bool active = (static_cast<int>(ui_state.active_mode) == i);
        SDL_Color fill = active ? SDL_Color{38, 112, 220, 255} : SDL_Color{228, 232, 238, 255};
        SDL_SetRenderDrawColor(renderer, fill.r, fill.g, fill.b, 255);
        SDL_RenderFillRect(renderer, &tab);
        SDL_SetRenderDrawColor(renderer, 180, 184, 192, 255);
        SDL_RenderDrawRect(renderer, &tab);
        SDL_Color tc = active ? SDL_Color{255, 255, 255, 255} : SDL_Color{60, 60, 60, 255};
        DrawText(renderer, font, tab_labels[i], tab.x + tab.w / 2 - 10, tab.y + 5, tc);
    }

    const ModeLayout l = LayoutForMode(ui_state.active_mode);
    std::string header, from_val, to_val, city_val, btn_label;
    SDL_Color btn_color{38, 112, 220, 255};
    RouteSearchInputField from_field = RouteSearchInputField::NONE;
    RouteSearchInputField to_field = RouteSearchInputField::NONE;
    RouteSearchInputField city_field = RouteSearchInputField::NONE;
    switch (ui_state.active_mode) {
    case RouteSearchMode::WALKING:
        header = "步行路线规划预览"; from_val = snapshot.route_from; to_val = snapshot.route_to;
        from_field = RouteSearchInputField::ROUTE_FROM; to_field = RouteSearchInputField::ROUTE_TO;
        btn_label = "显示结果"; btn_color = SDL_Color{38, 112, 220, 255}; break;
    case RouteSearchMode::RIDING:
        header = "骑行路线规划预览"; from_val = snapshot.ride_route_from; to_val = snapshot.ride_route_to;
        from_field = RouteSearchInputField::RIDE_ROUTE_FROM; to_field = RouteSearchInputField::RIDE_ROUTE_TO;
        btn_label = "显示结果"; btn_color = SDL_Color{180, 90, 30, 255}; break;
    case RouteSearchMode::TRANSIT:
        header = "公交路线规划"; city_val = snapshot.transit_city;
        from_val = snapshot.transit_route_from; to_val = snapshot.transit_route_to;
        city_field = RouteSearchInputField::TRANSIT_CITY;
        from_field = RouteSearchInputField::TRANSIT_ROUTE_FROM; to_field = RouteSearchInputField::TRANSIT_ROUTE_TO;
        btn_label = "发起请求"; btn_color = SDL_Color{40, 150, 90, 255}; break;
    case RouteSearchMode::MOTORCYCLE:
    default:
        header = "摩托路线规划预览"; from_val = snapshot.moto_route_from; to_val = snapshot.moto_route_to;
        from_field = RouteSearchInputField::MOTO_ROUTE_FROM; to_field = RouteSearchInputField::MOTO_ROUTE_TO;
        btn_label = "显示结果"; btn_color = SDL_Color{120, 60, 180, 255}; break;
    }
    DrawSectionHeader(renderer, font, header, l.header, width);
    if (l.hasCity) {
        DrawText(renderer, font, "城  市", kMargin, l.city + 4, SDL_Color{60, 60, 60, 255});
        DrawInputField(renderer, font, FullInputBox(l.city, width), city_val, "城市名",
                       ui_state.focused_field == city_field);
    }
    DrawText(renderer, font, "起  点", kMargin, l.from + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(l.from, width), from_val, "lat,lng (空=地图中心)",
                   ui_state.focused_field == from_field);
    DrawText(renderer, font, "终  点", kMargin, l.to + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(l.to, width), to_val, "lat,lng",
                   ui_state.focused_field == to_field);

    SDL_Rect btn = MainBtnRect(l.btn);
    SDL_SetRenderDrawColor(renderer, btn_color.r, btn_color.g, btn_color.b, 255);
    SDL_RenderFillRect(renderer, &btn);
    DrawText(renderer, font, btn_label, btn.x + 10, btn.y + 2, SDL_Color{255, 255, 255, 255});

    // 公交仅发起请求不画路线，不提供样式选择
    if (!l.hasCity) {
        DrawText(renderer, font, "路线样式", kMargin, LineStyleRowY(l.btn) + 4, SDL_Color{60, 60, 60, 255});
        const char* style_labels[2] = {"实线", "虚线"};
        for (int i = 0; i < 2; ++i) {
            SDL_Rect r = LineStyleBtnRect(i, l.btn);
            bool active = (snapshot.route_dashed == (i == 1));
            SDL_Color fill = active ? btn_color : SDL_Color{228, 232, 238, 255};
            SDL_SetRenderDrawColor(renderer, fill.r, fill.g, fill.b, 255);
            SDL_RenderFillRect(renderer, &r);
            SDL_SetRenderDrawColor(renderer, 180, 184, 192, 255);
            SDL_RenderDrawRect(renderer, &r);
            SDL_Color tc = active ? SDL_Color{255, 255, 255, 255} : SDL_Color{60, 60, 60, 255};
            DrawText(renderer, font, style_labels[i], r.x + r.w / 2 - 14, r.y + 2, tc);
        }
    }
}

RouteSearchPageAction HandleRouteSearchPageClick(int x, int y, int width, int /*height*/,
                                                 const RouteSearchRuntimeSnapshot& /*snapshot*/,
                                                 RouteSearchPageUiState& ui_state) {
    RouteSearchPageAction action;

    for (int i = 0; i < 4; ++i) {
        if (InRect(x, y, TabRect(i, width))) {
            action.type = RouteSearchPageAction::Type::SELECT_MODE;
            action.selected_mode = i;
            ui_state.active_mode = static_cast<RouteSearchMode>(i);
            ui_state.focused_field = RouteSearchInputField::NONE;
            return action;
        }
    }

    const ModeLayout l = LayoutForMode(ui_state.active_mode);
    RouteSearchInputField from_field = RouteSearchInputField::NONE;
    RouteSearchInputField to_field = RouteSearchInputField::NONE;
    RouteSearchInputField city_field = RouteSearchInputField::NONE;
    RouteSearchPageAction::Type run_type = RouteSearchPageAction::Type::RUN_ROUTE;
    switch (ui_state.active_mode) {
    case RouteSearchMode::WALKING:
        from_field = RouteSearchInputField::ROUTE_FROM; to_field = RouteSearchInputField::ROUTE_TO;
        run_type = RouteSearchPageAction::Type::RUN_ROUTE; break;
    case RouteSearchMode::RIDING:
        from_field = RouteSearchInputField::RIDE_ROUTE_FROM; to_field = RouteSearchInputField::RIDE_ROUTE_TO;
        run_type = RouteSearchPageAction::Type::RUN_RIDE_ROUTE; break;
    case RouteSearchMode::TRANSIT:
        city_field = RouteSearchInputField::TRANSIT_CITY;
        from_field = RouteSearchInputField::TRANSIT_ROUTE_FROM; to_field = RouteSearchInputField::TRANSIT_ROUTE_TO;
        run_type = RouteSearchPageAction::Type::RUN_TRANSIT_ROUTE; break;
    case RouteSearchMode::MOTORCYCLE:
    default:
        from_field = RouteSearchInputField::MOTO_ROUTE_FROM; to_field = RouteSearchInputField::MOTO_ROUTE_TO;
        run_type = RouteSearchPageAction::Type::RUN_MOTO_ROUTE; break;
    }

    if (l.hasCity && InRect(x, y, FullInputBox(l.city, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = city_field;
    } else if (InRect(x, y, FullInputBox(l.from, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = from_field;
    } else if (InRect(x, y, FullInputBox(l.to, width))) {
        action.type = RouteSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = to_field;
    } else if (InRect(x, y, MainBtnRect(l.btn))) {
        action.type = run_type;
    } else if (!l.hasCity && InRect(x, y, LineStyleBtnRect(0, l.btn))) {
        action.type = RouteSearchPageAction::Type::SELECT_LINE_STYLE;
        action.dashed = false;
        ui_state.focused_field = RouteSearchInputField::NONE;
    } else if (!l.hasCity && InRect(x, y, LineStyleBtnRect(1, l.btn))) {
        action.type = RouteSearchPageAction::Type::SELECT_LINE_STYLE;
        action.dashed = true;
        ui_state.focused_field = RouteSearchInputField::NONE;
    } else {
        ui_state.focused_field = RouteSearchInputField::NONE;
    }

    if (action.type == RouteSearchPageAction::Type::FOCUS_FIELD) {
        ui_state.focused_field = action.focused_field;
    } else if (action.type == RouteSearchPageAction::Type::RUN_ROUTE ||
               action.type == RouteSearchPageAction::Type::RUN_RIDE_ROUTE ||
               action.type == RouteSearchPageAction::Type::RUN_TRANSIT_ROUTE ||
               action.type == RouteSearchPageAction::Type::RUN_MOTO_ROUTE) {
        ui_state.focused_field = RouteSearchInputField::NONE;
    }

    return action;
}
