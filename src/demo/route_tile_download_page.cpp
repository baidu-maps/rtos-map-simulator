#include "demo/route_tile_download_page.h"

#include <algorithm>

namespace {
constexpr int kMargin = 12;
constexpr int kHeaderHeight = 28;
constexpr int kPathFieldHeight = 30;
constexpr int kButtonHeight = 28;
constexpr int kButtonGap = 8;
constexpr int kDownloadButtonW = 88;
constexpr int kCancelButtonW = 72;
constexpr int kDeleteButtonW = 72;
constexpr int kVisibleLogRows = 10;
constexpr int kLogRowHeight = 18;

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

SDL_Rect PathFieldRect(int width) {
    return SDL_Rect{kMargin, kHeaderHeight + kMargin, width - 2 * kMargin, kPathFieldHeight};
}

SDL_Rect LogRect(int width, int height) {
    const int top = kHeaderHeight + kMargin + kPathFieldHeight + kButtonHeight + 2 * kMargin + 24;
    return SDL_Rect{kMargin, top, width - 2 * kMargin, height - top - kMargin - 20};
}
}

void RenderRouteTileDownloadPage(SDL_Renderer* renderer,
                                 TTF_Font* font,
                                 int width,
                                 int height,
                                 const RouteTileRuntimeSnapshot& snapshot,
                                 RouteTileDownloadUiState& ui_state) {
    if (!renderer) {
        return;
    }
    SDL_Rect bg{0, 0, width, height};
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    SDL_RenderFillRect(renderer, &bg);

    DrawText(renderer, font, "RouteTileDownload", kMargin, 8, SDL_Color{30, 30, 30, 255});
    DrawText(renderer, font, "route file", kMargin, kHeaderHeight - 2, SDL_Color{90, 90, 90, 255});

    SDL_Rect path_rect = PathFieldRect(width);
    SDL_SetRenderDrawColor(renderer, ui_state.path_input_focused ? 52 : 220, ui_state.path_input_focused ? 120 : 220, ui_state.path_input_focused ? 246 : 220, 255);
    SDL_RenderFillRect(renderer, &path_rect);
    DrawText(renderer, font, snapshot.route_path, path_rect.x + 8, path_rect.y + 6, SDL_Color{25, 25, 25, 255});

    const int button_y = path_rect.y + path_rect.h + kMargin;
    SDL_Rect download_btn{kMargin, button_y, kDownloadButtonW, kButtonHeight};
    SDL_Rect cancel_btn{download_btn.x + download_btn.w + kButtonGap, button_y, kCancelButtonW, kButtonHeight};
    SDL_Rect delete_btn{cancel_btn.x + cancel_btn.w + kButtonGap, button_y, kDeleteButtonW, kButtonHeight};

    SDL_SetRenderDrawColor(renderer, 39, 167, 88, 255);
    SDL_RenderFillRect(renderer, &download_btn);
    SDL_SetRenderDrawColor(renderer, 120, 120, 120, 255);
    SDL_RenderFillRect(renderer, &cancel_btn);
    SDL_SetRenderDrawColor(renderer, 214, 62, 62, 255);
    SDL_RenderFillRect(renderer, &delete_btn);
    DrawText(renderer, font, "Download", download_btn.x + 8, download_btn.y + 6, SDL_Color{255, 255, 255, 255});
    DrawText(renderer, font, "Cancel", cancel_btn.x + 10, cancel_btn.y + 6, SDL_Color{255, 255, 255, 255});
    DrawText(renderer, font, "Delete", delete_btn.x + 10, delete_btn.y + 6, SDL_Color{255, 255, 255, 255});

    const std::string progress_text = "progress=" + std::to_string(snapshot.progress_percent) +
        "% completed=" + std::to_string(snapshot.completed_count) + "/" + std::to_string(snapshot.total_count) +
        " success=" + std::to_string(snapshot.success_count) + " fail=" + std::to_string(snapshot.failure_count);
    DrawText(renderer, font, progress_text, kMargin, button_y + kButtonHeight + 6, SDL_Color{60, 60, 60, 255});

    SDL_Rect log_rect = LogRect(width, height);
    SDL_SetRenderDrawColor(renderer, 236, 240, 244, 255);
    SDL_RenderFillRect(renderer, &log_rect);

    const int max_scroll = std::max(0, static_cast<int>(snapshot.log_lines.size()) - kVisibleLogRows);
    ui_state.log_scroll_index = std::clamp(ui_state.log_scroll_index, 0, max_scroll);
    const int start = ui_state.log_scroll_index;
    const int end = std::min(static_cast<int>(snapshot.log_lines.size()), start + kVisibleLogRows);
    for (int i = start; i < end; ++i) {
        const int row = i - start;
        DrawText(renderer, font, snapshot.log_lines[i], log_rect.x + 6, log_rect.y + 4 + row * kLogRowHeight,
                 SDL_Color{35, 35, 35, 255});
    }

    DrawText(renderer, font, snapshot.status_text, kMargin, height - 18, SDL_Color{50, 50, 50, 255});
}

RouteTileDownloadAction HandleRouteTileDownloadClick(int x,
                                                     int y,
                                                     int width,
                                                     int height,
                                                     const RouteTileRuntimeSnapshot& snapshot,
                                                     RouteTileDownloadUiState& ui_state) {
    (void)snapshot;
    (void)height;
    SDL_Rect path_rect = PathFieldRect(width);
    if (InRect(x, y, path_rect)) {
        ui_state.path_input_focused = true;
        ui_state.replace_on_next_input = true;
        ui_state.path_before_edit = snapshot.route_path;
        return RouteTileDownloadAction{RouteTileDownloadAction::Type::FOCUS_PATH};
    }
    ui_state.path_input_focused = false;

    const int button_y = path_rect.y + path_rect.h + kMargin;
    SDL_Rect download_btn{kMargin, button_y, kDownloadButtonW, kButtonHeight};
    SDL_Rect cancel_btn{download_btn.x + download_btn.w + kButtonGap, button_y, kCancelButtonW, kButtonHeight};
    SDL_Rect delete_btn{cancel_btn.x + cancel_btn.w + kButtonGap, button_y, kDeleteButtonW, kButtonHeight};
    if (InRect(x, y, download_btn)) {
        return RouteTileDownloadAction{RouteTileDownloadAction::Type::DOWNLOAD};
    }
    if (InRect(x, y, cancel_btn)) {
        return RouteTileDownloadAction{RouteTileDownloadAction::Type::CANCEL};
    }
    if (InRect(x, y, delete_btn)) {
        return RouteTileDownloadAction{RouteTileDownloadAction::Type::DELETE_ROUTE};
    }
    return {};
}

int UpdateRouteTileDownloadScroll(int mouse_x,
                                  int mouse_y,
                                  int wheel_y,
                                  int current_scroll,
                                  int log_count,
                                  int width,
                                  int height) {
    SDL_Rect log_rect = LogRect(width, height);
    if (!InRect(mouse_x, mouse_y, log_rect)) {
        return current_scroll;
    }
    const int max_scroll = std::max(0, log_count - kVisibleLogRows);
    if (wheel_y < 0) {
        return std::min(max_scroll, current_scroll + 1);
    }
    if (wheel_y > 0) {
        return std::max(0, current_scroll - 1);
    }
    return current_scroll;
}

bool HandleRouteTileDownloadTextInput(const char* text,
                                      RouteTileRuntimeSnapshot& snapshot,
                                      RouteTileDownloadUiState& ui_state) {
    if (!text || !text[0]) {
        return false;
    }
    if (ui_state.replace_on_next_input) {
        snapshot.route_path.clear();
        ui_state.replace_on_next_input = false;
    }
    snapshot.route_path += text;
    return true;
}

bool HandleRouteTileDownloadBackspace(RouteTileRuntimeSnapshot& snapshot) {
    if (snapshot.route_path.empty()) {
        return false;
    }
    snapshot.route_path.pop_back();
    return true;
}
