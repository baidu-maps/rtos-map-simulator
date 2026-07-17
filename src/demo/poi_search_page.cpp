#include "demo/poi_search_page.h"

#include <algorithm>
#include <cstdio>

namespace {

constexpr int kMargin = 10;
constexpr int kLabelW = 60;
constexpr int kInputH = 24;
constexpr int kInputGap = 6;
constexpr int kRowStep = kInputH + kInputGap;
constexpr int kBtnH = 24;

constexpr int kTitleY = 4;
constexpr int kPoiSectionY = kTitleY + 30;
constexpr int kPoiKeywordY = kPoiSectionY + kRowStep;
constexpr int kPoiCenterY = kPoiKeywordY + kRowStep;
constexpr int kPoiRadiusY = kPoiCenterY + kRowStep;
constexpr int kPoiBtnY = kPoiRadiusY + kRowStep;

constexpr int kListHeaderY = kPoiBtnY + kBtnH + 8;
constexpr int kListRowH = 34;
constexpr int kListVisibleRows = 8;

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

SDL_Rect SmallInputBox(int row_y) {
    return SDL_Rect{kMargin + kLabelW + 4, row_y, 80, kInputH};
}

SDL_Rect PoiBtnRect() {
    return SDL_Rect{kMargin, kPoiBtnY, 100, kBtnH};
}

SDL_Rect PoiListRect(int width, int height) {
    const int list_top = kListHeaderY + 18;
    return SDL_Rect{kMargin, list_top, width - 2 * kMargin, height - list_top - kMargin};
}

int PoiListMaxScroll(int item_count) {
    return std::max(0, item_count - kListVisibleRows);
}

std::string TruncateUtf8(const std::string& text, size_t max_chars) {
    if (text.size() <= max_chars) {
        return text;
    }
    size_t pos = 0;
    size_t chars = 0;
    while (pos < text.size() && chars < max_chars) {
        unsigned char c = static_cast<unsigned char>(text[pos]);
        size_t step = 1;
        if ((c & 0x80) == 0) {
            step = 1;
        } else if ((c & 0xE0) == 0xC0) {
            step = 2;
        } else if ((c & 0xF0) == 0xE0) {
            step = 3;
        } else if ((c & 0xF8) == 0xF0) {
            step = 4;
        }
        if (pos + step > text.size()) {
            break;
        }
        pos += step;
        ++chars;
    }
    return text.substr(0, pos) + "...";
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

SDL_Rect PoiResultRowRect(const SDL_Rect& list_rect, int visible_row) {
    return SDL_Rect{list_rect.x + 2, list_rect.y + 2 + visible_row * kListRowH,
                    list_rect.w - 4, kListRowH - 4};
}

} // namespace

void RenderPoiSearchPage(SDL_Renderer* renderer,
                         TTF_Font* font,
                         int width,
                         int height,
                         const PoiSearchRuntimeSnapshot& snapshot,
                         const PoiSearchPageUiState& ui_state) {
    if (!renderer) return;

    SDL_Rect bg{0, 0, width, height};
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    SDL_RenderFillRect(renderer, &bg);

    DrawText(renderer, font, "PoiSearch Demo", kMargin, kTitleY, SDL_Color{30, 30, 30, 255});

    DrawSectionHeader(renderer, font, "POI周边搜索", kPoiSectionY, width);

    DrawText(renderer, font, "关键字", kMargin, kPoiKeywordY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kPoiKeywordY, width),
                   snapshot.poi_keyword, "地铁站",
                   ui_state.focused_field == PoiSearchInputField::POI_KEYWORD);

    DrawText(renderer, font, "中心点", kMargin, kPoiCenterY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, FullInputBox(kPoiCenterY, width),
                   snapshot.poi_center, "lat,lng (空=地图中心)",
                   ui_state.focused_field == PoiSearchInputField::POI_CENTER);

    DrawText(renderer, font, "半径(m)", kMargin, kPoiRadiusY + 4, SDL_Color{60, 60, 60, 255});
    DrawInputField(renderer, font, SmallInputBox(kPoiRadiusY),
                   snapshot.poi_radius, "1000",
                   ui_state.focused_field == PoiSearchInputField::POI_RADIUS);

    SDL_Rect poi_btn = PoiBtnRect();
    SDL_SetRenderDrawColor(renderer, 39, 140, 88, 255);
    SDL_RenderFillRect(renderer, &poi_btn);
    DrawText(renderer, font, "搜索POI", poi_btn.x + 14, poi_btn.y + 2, SDL_Color{255, 255, 255, 255});

    const int result_count = static_cast<int>(snapshot.results.size());
    std::string list_title = "搜索结果";
    if (result_count > 0) {
        list_title += " (" + std::to_string(result_count) + ")";
    }
    DrawText(renderer, font, list_title, kMargin, kListHeaderY, SDL_Color{55, 100, 200, 255});

    SDL_Rect list_rect = PoiListRect(width, height);
    SDL_SetRenderDrawColor(renderer, 236, 240, 244, 255);
    SDL_RenderFillRect(renderer, &list_rect);

    if (!snapshot.list_hint.empty()) {
        DrawText(renderer, font, snapshot.list_hint, list_rect.x + 8, list_rect.y + 8,
                 SDL_Color{120, 120, 125, 255});
    } else if (result_count > 0) {
        const int max_scroll = PoiListMaxScroll(result_count);
        const int start = std::clamp(ui_state.list_scroll_index, 0, max_scroll);
        const int end = std::min(result_count, start + kListVisibleRows);
        for (int i = start; i < end; ++i) {
            const int visible_row = i - start;
            SDL_Rect row_rect = PoiResultRowRect(list_rect, visible_row);
            const bool selected = (snapshot.selected_index == i);
            SDL_Color row_bg = selected ? SDL_Color{210, 230, 255, 255} : SDL_Color{255, 255, 255, 255};
            SDL_SetRenderDrawColor(renderer, row_bg.r, row_bg.g, row_bg.b, 255);
            SDL_RenderFillRect(renderer, &row_rect);

            const auto& item = snapshot.results[static_cast<size_t>(i)];
            const std::string name_line = TruncateUtf8(item.name, 14);
            DrawText(renderer, font, name_line, row_rect.x + 6, row_rect.y + 4, SDL_Color{25, 25, 25, 255});

            char dist_buf[32];
            std::snprintf(dist_buf, sizeof(dist_buf), "%dm", item.distance_m);
            DrawText(renderer, font, dist_buf, row_rect.x + row_rect.w - 52, row_rect.y + 4,
                     SDL_Color{80, 120, 180, 255});
        }
        if (max_scroll > 0) {
            const float thumb_h = std::max(20.0f,
                static_cast<float>(list_rect.h) * static_cast<float>(kListVisibleRows) /
                static_cast<float>(result_count));
            const float thumb_y = list_rect.y + (list_rect.h - thumb_h) *
                (static_cast<float>(start) / static_cast<float>(max_scroll));
            SDL_Rect thumb{list_rect.x + list_rect.w - 4, static_cast<int>(thumb_y), 3, static_cast<int>(thumb_h)};
            SDL_SetRenderDrawColor(renderer, 160, 170, 185, 255);
            SDL_RenderFillRect(renderer, &thumb);
        }
    }
}

PoiSearchPageAction HandlePoiSearchPageClick(int x, int y, int width, int height,
                                             const PoiSearchRuntimeSnapshot& snapshot,
                                             PoiSearchPageUiState& ui_state) {
    PoiSearchPageAction action;

    if (InRect(x, y, FullInputBox(kPoiKeywordY, width))) {
        action.type = PoiSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = PoiSearchInputField::POI_KEYWORD;
    } else if (InRect(x, y, FullInputBox(kPoiCenterY, width))) {
        action.type = PoiSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = PoiSearchInputField::POI_CENTER;
    } else if (InRect(x, y, SmallInputBox(kPoiRadiusY))) {
        action.type = PoiSearchPageAction::Type::FOCUS_FIELD;
        action.focused_field = PoiSearchInputField::POI_RADIUS;
    } else if (InRect(x, y, PoiBtnRect())) {
        action.type = PoiSearchPageAction::Type::RUN_POI;
        ui_state.list_scroll_index = 0;
    } else {
        const SDL_Rect list_rect = PoiListRect(width, height);
        if (InRect(x, y, list_rect) && !snapshot.results.empty()) {
            const int result_count = static_cast<int>(snapshot.results.size());
            const int max_scroll = PoiListMaxScroll(result_count);
            const int start = std::clamp(ui_state.list_scroll_index, 0, max_scroll);
            const int rel_y = y - list_rect.y - 2;
            if (rel_y >= 0) {
                const int visible_row = rel_y / kListRowH;
                const int index = start + visible_row;
                if (index >= start && index < std::min(result_count, start + kListVisibleRows)) {
                    action.type = PoiSearchPageAction::Type::SELECT_RESULT;
                    action.selected_index = index;
                }
            }
        }
        if (action.type == PoiSearchPageAction::Type::NONE) {
            ui_state.focused_field = PoiSearchInputField::NONE;
        }
    }

    if (action.type == PoiSearchPageAction::Type::FOCUS_FIELD) {
        ui_state.focused_field = action.focused_field;
    } else if (action.type == PoiSearchPageAction::Type::RUN_POI ||
               action.type == PoiSearchPageAction::Type::SELECT_RESULT) {
        ui_state.focused_field = PoiSearchInputField::NONE;
    }

    return action;
}

int UpdatePoiSearchListScroll(int mouse_x,
                              int mouse_y,
                              int wheel_y,
                              int scroll_index,
                              int item_count,
                              int panel_x,
                              int panel_width,
                              int panel_height) {
    if (wheel_y == 0 || item_count <= kListVisibleRows) {
        return scroll_index;
    }
    const int local_x = mouse_x - panel_x;
    const int local_y = mouse_y;
    const SDL_Rect list_rect = PoiListRect(panel_width, panel_height);
    if (!InRect(local_x, local_y, list_rect)) {
        return scroll_index;
    }
    const int max_scroll = PoiListMaxScroll(item_count);
    if (wheel_y < 0) {
        return std::min(max_scroll, scroll_index + 1);
    }
    return std::max(0, scroll_index - 1);
}
