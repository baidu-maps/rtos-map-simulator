#include "demo/offline_download_page.h"

#include <algorithm>
#include <cstdio>

namespace {
constexpr int kMargin = 12;
constexpr int kHeaderHeight = 36;
constexpr int kRowHeight = 56;
constexpr int kVisibleRows = 6;
constexpr int kRefreshButtonW = 96;
constexpr int kRefreshButtonH = 28;
constexpr int kToggleButtonW = 110;
constexpr int kToggleButtonH = 28;
constexpr int kDownloadButtonW = 64;
constexpr int kDownloadButtonH = 24;
constexpr int kDeleteButtonW = 56;
constexpr int kButtonGap = 6;
constexpr int kSearchInputHeight = 30;
constexpr int kSearchButtonW = 72;
constexpr int kSearchAreaGap = 10;
constexpr int kNoMatchTipHeight = 22;

void DrawText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color) {
    if (!renderer || !font || text.empty()) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) return;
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

SDL_Rect ListRect(int width, int height) {
    const int search_area_h = kSearchInputHeight + kSearchAreaGap + kNoMatchTipHeight + kMargin;
    return SDL_Rect{kMargin, kHeaderHeight + kMargin, width - 2 * kMargin,
                    height - (kHeaderHeight + 2 * kMargin) - search_area_h};
}

SDL_Rect SearchInputRect(int width, int height) {
    SDL_Rect list_rect = ListRect(width, height);
    const int y = list_rect.y + list_rect.h + kSearchAreaGap;
    const int w = width - 2 * kMargin - kSearchButtonW - kButtonGap;
    return SDL_Rect{kMargin, y, w, kSearchInputHeight};
}

SDL_Rect SearchConfirmRect(int width, int height) {
    SDL_Rect input_rect = SearchInputRect(width, height);
    return SDL_Rect{input_rect.x + input_rect.w + kButtonGap, input_rect.y, kSearchButtonW, kSearchInputHeight};
}

SDL_Rect NoMatchTipRect(int width, int height) {
    SDL_Rect input_rect = SearchInputRect(width, height);
    return SDL_Rect{kMargin, input_rect.y + input_rect.h + 4, width - 2 * kMargin, kNoMatchTipHeight};
}

bool InRect(int x, int y, const SDL_Rect& rect) {
    return x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h;
}

std::string FormatBytesHuman(int64_t bytes) {
    if (bytes < 0) {
        return "-";
    }
    if (bytes == 0) {
        return "0 B";
    }
    static constexpr double kKb = 1024.0;
    static constexpr double kMb = kKb * 1024.0;
    static constexpr double kGb = kMb * 1024.0;
    char buf[32] = {};
    const double v = static_cast<double>(bytes);
    if (v >= kGb) {
        std::snprintf(buf, sizeof(buf), "%.2f GB", v / kGb);
    } else if (v >= kMb) {
        std::snprintf(buf, sizeof(buf), "%.2f MB", v / kMb);
    } else if (v >= kKb) {
        std::snprintf(buf, sizeof(buf), "%.1f KB", v / kKb);
    } else {
        std::snprintf(buf, sizeof(buf), "%lld B", static_cast<long long>(bytes));
    }
    return buf;
}

std::string FormatPackageSizeText(const OfflineCityViewItem& city) {
    if (city.total_bytes <= 0 && city.downloaded_bytes <= 0) {
        return "Size: -";
    }
    if (city.total_bytes > 0 && city.downloaded_bytes > 0 &&
        city.downloaded_bytes < city.total_bytes) {
        return "Size: " + FormatBytesHuman(city.downloaded_bytes) + " / " +
               FormatBytesHuman(city.total_bytes);
    }
    if (city.total_bytes > 0) {
        return "Size: " + FormatBytesHuman(city.total_bytes);
    }
    return "Size: " + FormatBytesHuman(city.downloaded_bytes);
}
}

void RenderOfflineDownloadPage(SDL_Renderer* renderer,
                               TTF_Font* font,
                               int width,
                               int height,
                               const OfflineRuntimeSnapshot& snapshot,
                               int scroll_index,
                               const OfflineDownloadPageUiState& ui_state) {
    if (!renderer) return;
    SDL_Rect bg{0, 0, width, height};
    SDL_SetRenderDrawColor(renderer, 248, 250, 252, 255);
    SDL_RenderFillRect(renderer, &bg);

    DrawText(renderer, font, "OfflineDownload", kMargin, 10, SDL_Color{30, 30, 30, 255});

    const bool show_downloaded = (ui_state.city_list_mode == OfflineCityListMode::DOWNLOADED);
    const bool show_all = !show_downloaded;
    const SDL_Color active_color{38, 112, 255, 255};
    const SDL_Color inactive_color{230, 233, 238, 255};
    SDL_Rect refresh_btn{width - kMargin - kRefreshButtonW, 8, kRefreshButtonW, kRefreshButtonH};

    // 切换按钮放在 Refresh 左侧：已下载 / 全部
    SDL_Rect all_btn{refresh_btn.x - kButtonGap - kToggleButtonW, 8, kToggleButtonW, kToggleButtonH};
    SDL_Rect downloaded_btn{all_btn.x - kButtonGap - kToggleButtonW, 8, kToggleButtonW, kToggleButtonH};

    SDL_SetRenderDrawColor(renderer,
                           show_downloaded ? active_color.r : inactive_color.r,
                           show_downloaded ? active_color.g : inactive_color.g,
                           show_downloaded ? active_color.b : inactive_color.b,
                           255);
    SDL_RenderFillRect(renderer, &downloaded_btn);
    DrawText(renderer, font, "已下载", downloaded_btn.x + 20, downloaded_btn.y + 7, SDL_Color{255, 255, 255, 255});

    SDL_SetRenderDrawColor(renderer,
                           show_all ? active_color.r : inactive_color.r,
                           show_all ? active_color.g : inactive_color.g,
                           show_all ? active_color.b : inactive_color.b,
                           255);
    SDL_RenderFillRect(renderer, &all_btn);
    DrawText(renderer, font, "全部", all_btn.x + 34, all_btn.y + 7, SDL_Color{255, 255, 255, 255});

    SDL_SetRenderDrawColor(renderer, 52, 120, 246, 255);
    SDL_RenderFillRect(renderer, &refresh_btn);
    DrawText(renderer, font, "Refresh", refresh_btn.x + 18, refresh_btn.y + 6, SDL_Color{255, 255, 255, 255});

    SDL_Rect list_rect = ListRect(width, height);
    SDL_SetRenderDrawColor(renderer, 236, 240, 244, 255);
    SDL_RenderFillRect(renderer, &list_rect);

    const int max_scroll = std::max(0, static_cast<int>(snapshot.cities.size()) - kVisibleRows);
    const int start = std::clamp(scroll_index, 0, max_scroll);
    const int end = std::min(static_cast<int>(snapshot.cities.size()), start + kVisibleRows);
    for (int i = start; i < end; ++i) {
        const int row = i - start;
        SDL_Rect row_rect{list_rect.x + 4, list_rect.y + 4 + row * kRowHeight, list_rect.w - 8, kRowHeight - 6};
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &row_rect);
        const auto& city = snapshot.cities[i];
        DrawText(renderer, font, city.city_name, row_rect.x + 8, row_rect.y + 6, SDL_Color{25, 25, 25, 255});
        const std::string detail_line = city.status_text + " " + std::to_string(city.progress_percent) + "% · " +
                                        FormatPackageSizeText(city);
        DrawText(renderer, font, detail_line, row_rect.x + 8, row_rect.y + 30, SDL_Color{80, 80, 80, 255});
        if (city.can_download) {
            int btn_right = row_rect.x + row_rect.w - 8;
            if (city.can_delete) {
                btn_right -= (kDeleteButtonW + kButtonGap);
            }
            SDL_Rect btn{btn_right - kDownloadButtonW, row_rect.y + (row_rect.h - kDownloadButtonH) / 2,
                         kDownloadButtonW, kDownloadButtonH};
            SDL_SetRenderDrawColor(renderer, 39, 167, 88, 255);
            SDL_RenderFillRect(renderer, &btn);
            DrawText(renderer, font, "Download", btn.x + 6, btn.y + 4, SDL_Color{255, 255, 255, 255});
        }
        if (city.can_delete) {
            SDL_Rect del_btn{row_rect.x + row_rect.w - kDeleteButtonW - 8,
                             row_rect.y + (row_rect.h - kDownloadButtonH) / 2,
                             kDeleteButtonW, kDownloadButtonH};
            SDL_SetRenderDrawColor(renderer, 214, 62, 62, 255);
            SDL_RenderFillRect(renderer, &del_btn);
            DrawText(renderer, font, "Delete", del_btn.x + 8, del_btn.y + 4, SDL_Color{255, 255, 255, 255});
        }
    }

    SDL_Rect search_input = SearchInputRect(width, height);
    SDL_Rect search_confirm = SearchConfirmRect(width, height);
    SDL_SetRenderDrawColor(renderer, ui_state.search_input_focused ? 220 : 255,
                           ui_state.search_input_focused ? 235 : 255,
                           ui_state.search_input_focused ? 255 : 255, 255);
    SDL_RenderFillRect(renderer, &search_input);
    SDL_SetRenderDrawColor(renderer, ui_state.search_input_focused ? 56 : 180,
                           ui_state.search_input_focused ? 120 : 186,
                           ui_state.search_input_focused ? 240 : 194, 255);
    SDL_RenderDrawRect(renderer, &search_input);
    const std::string search_text = ui_state.search_input_text.empty() ? "输入离线包name（为空显示全部）"
                                                                        : ui_state.search_input_text;
    const SDL_Color search_color = ui_state.search_input_text.empty() ? SDL_Color{150, 150, 150, 255}
                                                                       : SDL_Color{20, 20, 20, 255};
    DrawText(renderer, font, search_text, search_input.x + 6, search_input.y + 7, search_color);

    SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
    SDL_RenderFillRect(renderer, &search_confirm);
    DrawText(renderer, font, "确认", search_confirm.x + 18, search_confirm.y + 7, SDL_Color{255, 255, 255, 255});

    if (ui_state.show_no_match_tip) {
        SDL_Rect tip_rect = NoMatchTipRect(width, height);
        DrawText(renderer, font, "没有对应的离线包", tip_rect.x, tip_rect.y + 2, SDL_Color{200, 55, 55, 255});
    }

    DrawText(renderer, font, snapshot.status_text, kMargin, height - 18, SDL_Color{50, 50, 50, 255});
}

OfflineDownloadAction HandleOfflineDownloadClick(int x,
                                                 int y,
                                                 int width,
                                                 int height,
                                                 const OfflineRuntimeSnapshot& snapshot,
                                                 int scroll_index,
                                                 const OfflineDownloadPageUiState& ui_state) {
    (void)height;
    (void)ui_state;
    SDL_Rect refresh_btn{width - kMargin - kRefreshButtonW, 8, kRefreshButtonW, kRefreshButtonH};
    if (InRect(x, y, refresh_btn)) {
        return OfflineDownloadAction{OfflineDownloadAction::Type::REFRESH, ""};
    }
    // 切换按钮放在 Refresh 左侧：已下载 / 全部
    SDL_Rect all_btn{refresh_btn.x - kButtonGap - kToggleButtonW, 8, kToggleButtonW, kToggleButtonH};
    SDL_Rect downloaded_btn{all_btn.x - kButtonGap - kToggleButtonW, 8, kToggleButtonW, kToggleButtonH};
    if (InRect(x, y, downloaded_btn) && ui_state.city_list_mode != OfflineCityListMode::DOWNLOADED) {
        return OfflineDownloadAction{OfflineDownloadAction::Type::SWITCH_TO_DOWNLOADED_LIST, ""};
    }
    if (InRect(x, y, all_btn) && ui_state.city_list_mode != OfflineCityListMode::ALL) {
        return OfflineDownloadAction{OfflineDownloadAction::Type::SWITCH_TO_ALL_LIST, ""};
    }
    const SDL_Rect search_input = SearchInputRect(width, height);
    // 给输入框 hitbox 留一点边界容差，避免用户点到边缘像素却没有触发聚焦
    const SDL_Rect search_input_hit{
        std::max(search_input.x - 2, 0),
        std::max(search_input.y - 2, 0),
        std::max(search_input.w + 4, 0),
        std::max(search_input.h + 4, 0)};
    if (InRect(x, y, search_input_hit)) {
        return OfflineDownloadAction{OfflineDownloadAction::Type::FOCUS_SEARCH_INPUT, ""};
    }
    const SDL_Rect search_confirm = SearchConfirmRect(width, height);
    if (InRect(x, y, search_confirm)) {
        return OfflineDownloadAction{OfflineDownloadAction::Type::CONFIRM_SEARCH, ""};
    }

    SDL_Rect list_rect = ListRect(width, height);
    if (!InRect(x, y, list_rect)) {
        return {};
    }
    const int max_scroll = std::max(0, static_cast<int>(snapshot.cities.size()) - kVisibleRows);
    const int start = std::clamp(scroll_index, 0, max_scroll);
    const int row = (y - (list_rect.y + 4)) / kRowHeight;
    const int idx = start + row;
    if (idx < 0 || idx >= static_cast<int>(snapshot.cities.size())) {
        return {};
    }
    SDL_Rect row_rect{list_rect.x + 4, list_rect.y + 4 + row * kRowHeight, list_rect.w - 8, kRowHeight - 6};
    SDL_Rect del_btn{row_rect.x + row_rect.w - kDeleteButtonW - 8,
                     row_rect.y + (row_rect.h - kDownloadButtonH) / 2,
                     kDeleteButtonW, kDownloadButtonH};
    if (snapshot.cities[idx].can_delete && InRect(x, y, del_btn)) {
        return OfflineDownloadAction{OfflineDownloadAction::Type::DELETE_CITY_PACKAGE, snapshot.cities[idx].city_name};
    }
    int btn_right = row_rect.x + row_rect.w - 8;
    if (snapshot.cities[idx].can_delete) {
        btn_right -= (kDeleteButtonW + kButtonGap);
    }
    SDL_Rect btn{btn_right - kDownloadButtonW, row_rect.y + (row_rect.h - kDownloadButtonH) / 2,
                 kDownloadButtonW, kDownloadButtonH};
    if (snapshot.cities[idx].can_download && InRect(x, y, btn)) {
        return OfflineDownloadAction{OfflineDownloadAction::Type::DOWNLOAD, snapshot.cities[idx].city_name};
    }
    return {};
}

int UpdateOfflineDownloadScroll(int mouse_x,
                                int mouse_y,
                                int wheel_y,
                                int current_scroll,
                                int city_count,
                                int width,
                                int height) {
    SDL_Rect list_rect = ListRect(width, height);
    if (!InRect(mouse_x, mouse_y, list_rect)) {
        return current_scroll;
    }
    const int max_scroll = std::max(0, city_count - kVisibleRows);
    int next = current_scroll;
    if (wheel_y < 0) {
        next = std::min(max_scroll, next + 1);
    } else if (wheel_y > 0) {
        next = std::max(0, next - 1);
    }
    return next;
}
