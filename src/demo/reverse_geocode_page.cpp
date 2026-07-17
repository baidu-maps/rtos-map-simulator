#include "demo/reverse_geocode_page.h"

#include <algorithm>
#include <cstdio>

namespace {
constexpr int kMargin = 12;
constexpr int kHeaderHeight = 28;
constexpr int kFieldHeight = 30;
constexpr int kFieldGap = 8;
constexpr int kConfirmButtonW = 88;
constexpr int kConfirmButtonH = 30;
constexpr int kVisibleBodyRows = 14;
constexpr int kBodyRowHeight = 18;

void DrawText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color) {
    if (!renderer || !font || text.empty()) {
        return;
    }
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) {
        return;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (!tex) {
        SDL_FreeSurface(surf);
        return;
    }
    SDL_Rect dst{x, y, surf->w, surf->h};
    SDL_RenderCopy(renderer, tex, nullptr, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

bool InRect(int x, int y, const SDL_Rect& rect) {
    return x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h;
}

SDL_Rect LatFieldRect(int width) {
    return SDL_Rect{kMargin, kHeaderHeight + kMargin, width - 2 * kMargin, kFieldHeight};
}

SDL_Rect LonFieldRect(int width) {
    SDL_Rect lat = LatFieldRect(width);
    return SDL_Rect{kMargin, lat.y + lat.h + kFieldGap, width - 2 * kMargin, kFieldHeight};
}

SDL_Rect ConfirmButtonRect(int width) {
    SDL_Rect lon = LonFieldRect(width);
    return SDL_Rect{kMargin, lon.y + lon.h + kMargin, kConfirmButtonW, kConfirmButtonH};
}

SDL_Rect BodyRect(int width, int height) {
    SDL_Rect confirm = ConfirmButtonRect(width);
    const int top = confirm.y + confirm.h + kMargin + 18;
    return SDL_Rect{kMargin, top, width - 2 * kMargin, height - top - kMargin - 20};
}

void DrawInputField(SDL_Renderer* renderer,
                    TTF_Font* font,
                    const SDL_Rect& rect,
                    const std::string& label,
                    const std::string& value,
                    const std::string& placeholder,
                    bool focused) {
    DrawText(renderer, font, label, rect.x, rect.y - 16, SDL_Color{90, 90, 90, 255});
    SDL_SetRenderDrawColor(renderer, focused ? 52 : 255, focused ? 120 : 255, focused ? 246 : 255, 255);
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, focused ? 38 : 180, focused ? 112 : 184, focused ? 255 : 190, 255);
    SDL_RenderDrawRect(renderer, &rect);
    const std::string& display = value.empty() ? placeholder : value;
    SDL_Color color = value.empty() ? SDL_Color{150, 150, 150, 255} : SDL_Color{20, 20, 20, 255};
    DrawText(renderer, font, display, rect.x + 8, rect.y + 6, color);
}
} // namespace

void RenderReverseGeocodePage(SDL_Renderer* renderer,
                              TTF_Font* font,
                              int width,
                              int height,
                              const ReverseGeocodeRuntimeSnapshot& snapshot,
                              ReverseGeocodeUiState& ui_state) {
    if (!renderer) {
        return;
    }
    SDL_Rect bg{0, 0, width, height};
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    SDL_RenderFillRect(renderer, &bg);

    DrawText(renderer, font, "ReverseGeocode", kMargin, 8, SDL_Color{30, 30, 30, 255});

    SDL_Rect lat_rect = LatFieldRect(width);
    SDL_Rect lon_rect = LonFieldRect(width);
    SDL_Rect confirm_rect = ConfirmButtonRect(width);
    SDL_Rect body_rect = BodyRect(width, height);

    DrawInputField(renderer, font, lat_rect, "latitude", ui_state.lat_text, "34.219722", ui_state.lat_input_focused);
    DrawInputField(renderer, font, lon_rect, "longitude", ui_state.lon_text, "108.959444", ui_state.lon_input_focused);

    SDL_SetRenderDrawColor(renderer, snapshot.requesting ? 150 : 38, snapshot.requesting ? 150 : 112, snapshot.requesting ? 150 : 255, 255);
    SDL_RenderFillRect(renderer, &confirm_rect);
    DrawText(renderer, font, snapshot.requesting ? "..." : "Confirm", confirm_rect.x + 12, confirm_rect.y + 7,
             SDL_Color{255, 255, 255, 255});

    DrawText(renderer, font, "response body", kMargin, body_rect.y - 18, SDL_Color{90, 90, 90, 255});
    SDL_SetRenderDrawColor(renderer, 236, 240, 244, 255);
    SDL_RenderFillRect(renderer, &body_rect);

    const int max_scroll = std::max(0, static_cast<int>(snapshot.body_lines.size()) - kVisibleBodyRows);
    ui_state.body_scroll_index = std::clamp(ui_state.body_scroll_index, 0, max_scroll);
    const int start = ui_state.body_scroll_index;
    const int end = std::min(static_cast<int>(snapshot.body_lines.size()), start + kVisibleBodyRows);
    for (int i = start; i < end; ++i) {
        const int row = i - start;
        DrawText(renderer, font, snapshot.body_lines[i], body_rect.x + 6, body_rect.y + 4 + row * kBodyRowHeight,
                 SDL_Color{35, 35, 35, 255});
    }

    DrawText(renderer, font, snapshot.status_text, kMargin, height - 18, SDL_Color{50, 50, 50, 255});
}

ReverseGeocodeAction HandleReverseGeocodeClick(int x,
                                               int y,
                                               int width,
                                               int height,
                                               const ReverseGeocodeRuntimeSnapshot& snapshot,
                                               ReverseGeocodeUiState& ui_state) {
    (void)height;
    SDL_Rect lat_rect = LatFieldRect(width);
    SDL_Rect lon_rect = LonFieldRect(width);
    SDL_Rect confirm_rect = ConfirmButtonRect(width);

    if (InRect(x, y, lat_rect)) {
        ui_state.lat_input_focused = true;
        ui_state.lon_input_focused = false;
        return ReverseGeocodeAction{ReverseGeocodeAction::Type::FOCUS_LAT};
    }
    if (InRect(x, y, lon_rect)) {
        ui_state.lat_input_focused = false;
        ui_state.lon_input_focused = true;
        return ReverseGeocodeAction{ReverseGeocodeAction::Type::FOCUS_LON};
    }
    if (InRect(x, y, confirm_rect) && !snapshot.requesting) {
        ui_state.lat_input_focused = false;
        ui_state.lon_input_focused = false;
        return ReverseGeocodeAction{ReverseGeocodeAction::Type::CONFIRM};
    }
    ui_state.lat_input_focused = false;
    ui_state.lon_input_focused = false;
    return {};
}

int UpdateReverseGeocodeScroll(int mouse_x,
                               int mouse_y,
                               int wheel_y,
                               int current_scroll,
                               int body_line_count,
                               int width,
                               int height) {
    SDL_Rect body_rect = BodyRect(width, height);
    if (!InRect(mouse_x, mouse_y, body_rect)) {
        return current_scroll;
    }
    const int max_scroll = std::max(0, body_line_count - kVisibleBodyRows);
    int next = current_scroll;
    if (wheel_y < 0) {
        next = std::min(max_scroll, next + 1);
    } else if (wheel_y > 0) {
        next = std::max(0, next - 1);
    }
    return next;
}

bool HandleReverseGeocodeTextInput(const char* text, ReverseGeocodeUiState& ui_state) {
    if (!text || text[0] == '\0') {
        return false;
    }
    if (ui_state.lat_input_focused) {
        ui_state.lat_text += text;
        return true;
    }
    if (ui_state.lon_input_focused) {
        ui_state.lon_text += text;
        return true;
    }
    return false;
}

bool HandleReverseGeocodeBackspace(ReverseGeocodeUiState& ui_state) {
    if (ui_state.lat_input_focused && !ui_state.lat_text.empty()) {
        ui_state.lat_text.pop_back();
        return true;
    }
    if (ui_state.lon_input_focused && !ui_state.lon_text.empty()) {
        ui_state.lon_text.pop_back();
        return true;
    }
    return false;
}
