#include "demo/mecp_page.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
constexpr int kM = 10;          // margin
constexpr int kRowH = 22;       // text row height
constexpr int kBtnH = 26;
constexpr int kBtnGap = 6;
constexpr int kInputH = 26;
constexpr int kSectionGap = 8;

// layout sections (y-positions computed per render pass)
struct Layout {
    int w;
    int h;
    // section tops
    int sec_toolbar;   // row of action buttons
    int sec_config;    // update_config row
    int sec_download;  // download data inputs
    int sec_recognize; // recognize inputs
    int sec_datasets;  // local datasets list
    int sec_results;   // recognize results
    int sec_log;       // log
};

Layout BuildLayout(int width, int height) {
    Layout l{};
    l.w = width;
    l.h = height;
    int y = kM;
    l.sec_toolbar = y;      y += kBtnH + kSectionGap;
    l.sec_config  = y;      y += kBtnH + kSectionGap;
    l.sec_download = y;     y += kInputH * 2 + kRowH + kBtnH + kSectionGap;
    l.sec_recognize = y;    y += kInputH * 2 + kRowH * 2 + kBtnH + kSectionGap;
    l.sec_datasets = y;     y += kRowH + kBtnH * 3 + kSectionGap;
    l.sec_results  = y;     y += kRowH * 3 + kSectionGap;
    l.sec_log      = y;     // remaining
    return l;
}

void DrawText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text,
              int x, int y, SDL_Color color) {
    if (!renderer || !font || text.empty()) return;
    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);
    if (!surf) return;
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    if (tex) {
        SDL_Rect dst{x, y, surf->w, surf->h};
        SDL_RenderCopy(renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

SDL_Rect Btn(int x, int y, int w, int h) { return SDL_Rect{x, y, w, h}; }

void DrawBtn(SDL_Renderer* r, TTF_Font* f, const SDL_Rect& rect,
             const std::string& label, SDL_Color bg, bool enabled = true) {
    SDL_Color actual_bg = enabled ? bg : SDL_Color{160, 160, 160, 255};
    SDL_SetRenderDrawColor(r, actual_bg.r, actual_bg.g, actual_bg.b, 255);
    SDL_RenderFillRect(r, &rect);
    DrawText(r, f, label, rect.x + 6, rect.y + 5, SDL_Color{255, 255, 255, 255});
}

void DrawInput(SDL_Renderer* r, TTF_Font* f, const SDL_Rect& rect,
               const std::string& label, const std::string& value, bool focused) {
    SDL_Color bg = focused ? SDL_Color{210, 230, 255, 255} : SDL_Color{248, 248, 248, 255};
    SDL_Color border = focused ? SDL_Color{50, 110, 240, 255} : SDL_Color{180, 182, 186, 255};
    SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(r, &rect);
    SDL_SetRenderDrawColor(r, border.r, border.g, border.b, 255);
    SDL_RenderDrawRect(r, &rect);
    std::string disp = label + ": " + (value.empty() ? " " : value);
    DrawText(r, f, disp, rect.x + 4, rect.y + 4, SDL_Color{20, 20, 20, 255});
}

bool InRect(int x, int y, const SDL_Rect& r) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

// Coord type name
const char* CoordTypeName(int t) {
    switch (t) {
    case 0: return "WGS84";
    case 1: return "GCJ02";
    case 2: return "BD09LL";
    default: return "Unknown";
    }
}

// Place type name
const char* PlaceTypeName(int t) {
    switch (t) {
    case 1: return "Airport"; case 2: return "Train"; case 3: return "Mall";
    case 4: return "Subway"; case 5: return "Bus"; case 6: return "Fuel";
    case 7: return "School"; case 8: return "Hospital"; case 9: return "Residential";
    case 10: return "Scenic"; case 11: return "Park"; case 12: return "Freeway";
    case 13: return "Water";
    default: return "Unknown";
    }
}
} // namespace

void RenderMecpPage(SDL_Renderer* renderer, TTF_Font* font,
                    int width, int height,
                    const MecpRuntimeSnapshot& snap,
                    const MecpPageUiState& ui) {
    if (!renderer) return;

    SDL_Rect bg{0, 0, width, height};
    SDL_SetRenderDrawColor(renderer, 245, 248, 252, 255);
    SDL_RenderFillRect(renderer, &bg);

    // clip to panel area and offset all drawing by -page_scroll_offset
    SDL_Rect clip{0, 0, width, height};
    SDL_RenderSetClipRect(renderer, &clip);

    const int scroll = ui.page_scroll_offset;

    const SDL_Color kBlue{38, 112, 255, 255};
    const SDL_Color kGreen{39, 160, 80, 255};
    const SDL_Color kRed{200, 55, 55, 255};
    const SDL_Color kGray{110, 110, 110, 255};
    const SDL_Color kOrange{200, 110, 30, 255};

    int x = kM;
    int y = kM - scroll;

    // title
    DrawText(renderer, font, "Mecp Demo", x, y, SDL_Color{30, 30, 30, 255});
    // status
    DrawText(renderer, font, snap.status_text, x + 90, y, SDL_Color{60, 80, 140, 255});
    y += kRowH + 4;

    // ---- Toolbar: Init / Uninit / Query ----
    const int btn_w1 = 60;
    SDL_Rect btn_init = Btn(x, y, btn_w1, kBtnH);
    DrawBtn(renderer, font, btn_init, "Init", kBlue, !snap.initialized);
    SDL_Rect btn_uninit = Btn(x + btn_w1 + kBtnGap, y, btn_w1, kBtnH);
    DrawBtn(renderer, font, btn_uninit, "Uninit", kRed, snap.initialized);
    SDL_Rect btn_query = Btn(x + (btn_w1 + kBtnGap) * 2, y, btn_w1, kBtnH);
    DrawBtn(renderer, font, btn_query, "Query", kBlue, snap.initialized);
    y += kBtnH + kSectionGap;

    // ---- UpdateConfig ----
    DrawText(renderer, font, "UpdateConfig:", x, y + 5, SDL_Color{50, 50, 50, 255});
    const int cfg_x = x + 100;
    const int chk_sz = 16;
    SDL_Rect chk_rect{cfg_x, y + 5, chk_sz, chk_sz};
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
    SDL_RenderFillRect(renderer, &chk_rect);
    SDL_SetRenderDrawColor(renderer, 80, 80, 80, 255);
    SDL_RenderDrawRect(renderer, &chk_rect);
    if (ui.encrypt_enable) {
        SDL_Rect fill{chk_rect.x + 3, chk_rect.y + 3, chk_sz - 6, chk_sz - 6};
        SDL_SetRenderDrawColor(renderer, 38, 112, 255, 255);
        SDL_RenderFillRect(renderer, &fill);
    }
    DrawText(renderer, font, "encrypt", cfg_x + chk_sz + 4, y + 5, SDL_Color{50, 50, 50, 255});
    SDL_Rect inp_key = Btn(cfg_x + chk_sz + 70, y, 160, kInputH);
    DrawInput(renderer, font, inp_key, "custom key(32)", ui.key_text,
              ui.focused_field == MecpInputField::REQUEST_KEY);
    SDL_Rect btn_cfg = Btn(cfg_x + chk_sz + 70 + 164, y, 60, kBtnH);
    DrawBtn(renderer, font, btn_cfg, "Apply", kOrange, snap.initialized);
    y += kBtnH + kSectionGap;

    // ---- Download Data ----
    SDL_SetRenderDrawColor(renderer, 200, 210, 225, 255);
    SDL_RenderDrawLine(renderer, x, y, width - kM, y);
    y += 4;
    DrawText(renderer, font, "Download Data", x, y, SDL_Color{40, 60, 120, 255});
    y += kRowH;

    SDL_Rect inp_lat = Btn(x, y, (width - 3 * kM) / 2, kInputH);
    DrawInput(renderer, font, inp_lat, "lat", ui.lat_text,
              ui.focused_field == MecpInputField::LAT);
    SDL_Rect inp_lng = Btn(x + inp_lat.w + kM, y, inp_lat.w, kInputH);
    DrawInput(renderer, font, inp_lng, "lng", ui.lng_text,
              ui.focused_field == MecpInputField::LNG);
    y += kInputH + 4;

    SDL_Rect inp_dl_radius = Btn(x, y, (width - 3 * kM) / 2, kInputH);
    DrawInput(renderer, font, inp_dl_radius, "radius(0=default)", ui.download_radius_text,
              ui.focused_field == MecpInputField::DOWNLOAD_RADIUS);
    y += kInputH + 4;

    // place_type selector (simplified: show name + two arrows)
    char pt_buf[64];
    std::snprintf(pt_buf, sizeof(pt_buf), "PlaceType: %s(%d)", PlaceTypeName(ui.place_type), ui.place_type);
    DrawText(renderer, font, pt_buf, x, y + 4, SDL_Color{50, 50, 50, 255});

    // coord_type selector
    char ct_buf[48];
    std::snprintf(ct_buf, sizeof(ct_buf), "CoordType: [%s]", CoordTypeName(ui.coord_type));
    const int ct_w = 130;
    SDL_Rect btn_coord_type = Btn(x + (width - 2 * kM) / 2, y, ct_w, kBtnH);
    DrawBtn(renderer, font, btn_coord_type, ct_buf, kGray);

    y += kRowH;

    SDL_Rect btn_dl = Btn(x, y, 110, kBtnH);
    DrawBtn(renderer, font, btn_dl, "RequestData", kGreen, snap.initialized);
    y += kBtnH + kSectionGap;

    // ---- Recognize ----
    SDL_SetRenderDrawColor(renderer, 200, 210, 225, 255);
    SDL_RenderDrawLine(renderer, x, y, width - kM, y);
    y += 4;
    DrawText(renderer, font, "Recognize", x, y, SDL_Color{40, 60, 120, 255});
    y += kRowH;

    SDL_Rect rec_lat = Btn(x, y, (width - 3 * kM) / 2, kInputH);
    DrawInput(renderer, font, rec_lat, "lat", ui.rec_lat_text,
              ui.focused_field == MecpInputField::RECOGNIZE_LAT);
    SDL_Rect rec_lng = Btn(x + rec_lat.w + kM, y, rec_lat.w, kInputH);
    DrawInput(renderer, font, rec_lng, "lng", ui.rec_lng_text,
              ui.focused_field == MecpInputField::RECOGNIZE_LNG);
    y += kInputH + 4;

    SDL_Rect rec_radius = Btn(x, y, (width - 3 * kM) / 2, kInputH);
    DrawInput(renderer, font, rec_radius, "recog_r", ui.rec_radius_text,
              ui.focused_field == MecpInputField::RECOGNIZE_RADIUS);
    SDL_Rect rec_poi_r = Btn(x + rec_radius.w + kM, y, rec_radius.w, kInputH);
    DrawInput(renderer, font, rec_poi_r, "poi_r", ui.rec_poi_radius_text,
              ui.focused_field == MecpInputField::RECOGNIZE_POI_RADIUS);
    y += kInputH + 4;

    char rec_pt_buf[64];
    std::snprintf(rec_pt_buf, sizeof(rec_pt_buf), "PlaceType: %s(%d)",
                  PlaceTypeName(ui.rec_place_type), ui.rec_place_type);
    DrawText(renderer, font, rec_pt_buf, x, y + 4, SDL_Color{50, 50, 50, 255});
    y += kRowH;

    SDL_Rect btn_rec = Btn(x, y, 80, kBtnH);
    DrawBtn(renderer, font, btn_rec, "Recognize", kBlue, snap.initialized);
    y += kBtnH + kSectionGap;

    // ---- Local Datasets ----
    SDL_SetRenderDrawColor(renderer, 200, 210, 225, 255);
    SDL_RenderDrawLine(renderer, x, y, width - kM, y);
    y += 4;
    char ds_hdr[64];
    std::snprintf(ds_hdr, sizeof(ds_hdr), "Datasets (%d)", (int)snap.local_datasets.size());
    DrawText(renderer, font, ds_hdr, x, y, SDL_Color{40, 60, 120, 255});
    y += kRowH;

    constexpr int kDsVisibleRows = 3;
    const int max_ds_scroll = std::max(0, (int)snap.local_datasets.size() - kDsVisibleRows);
    const int ds_start = std::clamp(ui.dataset_scroll_index, 0, max_ds_scroll);
    const int ds_end = std::min((int)snap.local_datasets.size(), ds_start + kDsVisibleRows);

    for (int i = ds_start; i < ds_end; ++i) {
        const auto& ds = snap.local_datasets[static_cast<size_t>(i)];
        SDL_Rect row{x, y, width - 2 * kM, kRowH};
        bool selected = (i == snap.selected_dataset_index);
        SDL_SetRenderDrawColor(renderer,
                               selected ? 190 : 230,
                               selected ? 215 : 235,
                               selected ? 255 : 245, 255);
        SDL_RenderFillRect(renderer, &row);
        char buf[128];
        std::snprintf(buf, sizeof(buf), "[%d] %s %s sz=%.1fMB",
                      i, ds.city_name.c_str(), PlaceTypeName(ds.place_type), ds.data_size_mb);
        DrawText(renderer, font, buf, x + 4, y + 3, SDL_Color{20, 20, 20, 255});
        y += kRowH + 2;
    }
    if (snap.local_datasets.empty()) {
        DrawText(renderer, font, "(no local datasets)", x + 4, y + 3, SDL_Color{140, 140, 140, 255});
        y += kRowH + 2;
    }

    SDL_Rect btn_del = Btn(x, y, 110, kBtnH);
    DrawBtn(renderer, font, btn_del, "DelSelected", kRed,
            snap.initialized && snap.selected_dataset_index >= 0);
    y += kBtnH + kSectionGap;

    // ---- Recognize Results ----
    SDL_SetRenderDrawColor(renderer, 200, 210, 225, 255);
    SDL_RenderDrawLine(renderer, x, y, width - kM, y);
    y += 4;
    DrawText(renderer, font, "Recognize Results", x, y, SDL_Color{40, 60, 120, 255});
    y += kRowH;

    if (snap.recognize_results.empty()) {
        DrawText(renderer, font, "(no results)", x + 4, y, SDL_Color{140, 140, 140, 255});
        y += kRowH;
    } else {
        constexpr int kResVisible = 20;
        for (const auto& entry : snap.recognize_results) {
            char header[80];
            std::snprintf(header, sizeof(header), "idx=%d type=%s err=%d count=%d",
                          entry.index, PlaceTypeName(entry.place_type),
                          entry.error_code, (int)entry.results.size());
            DrawText(renderer, font, header, x + 4, y, SDL_Color{40, 40, 40, 255});
            y += kRowH;
            int shown = 0;
            for (const auto& r : entry.results) {
                if (shown >= kResVisible) break;
                char rbuf[120];
                std::snprintf(rbuf, sizeof(rbuf), "  %s in=%s dist=%.0fm",
                              r.name.empty() ? r.uid.c_str() : r.name.c_str(),
                              r.is_in_aoi_area ? "Y" : "N", r.distance_near);
                DrawText(renderer, font, rbuf, x + 4, y, SDL_Color{60, 60, 80, 255});
                y += kRowH;
                ++shown;
            }
        }
    }
    y += kSectionGap;

    // ---- Log ----
    SDL_SetRenderDrawColor(renderer, 200, 210, 225, 255);
    SDL_RenderDrawLine(renderer, x, y, width - kM, y);
    y += 4;
    DrawText(renderer, font, "Log", x, y, SDL_Color{40, 60, 120, 255});
    y += kRowH;

    const int log_area_h = std::max(60, height - y - kM);
    const int log_visible = std::max(1, log_area_h / kRowH);
    const int max_log_scroll = std::max(0, (int)snap.log_lines.size() - log_visible);
    const int log_start = std::clamp(ui.log_scroll_index, 0, max_log_scroll);
    const int log_end = std::min((int)snap.log_lines.size(), log_start + log_visible);

    SDL_Rect log_bg{x, y, width - 2 * kM, log_area_h};
    SDL_SetRenderDrawColor(renderer, 230, 234, 240, 255);
    SDL_RenderFillRect(renderer, &log_bg);

    for (int i = log_start; i < log_end; ++i) {
        DrawText(renderer, font, snap.log_lines[static_cast<size_t>(i)],
                 x + 3, y + (i - log_start) * kRowH + 2, SDL_Color{30, 30, 50, 255});
    }
    SDL_RenderSetClipRect(renderer, nullptr);
}

MecpAction HandleMecpClick(int x, int y, int width, int height,
                            const MecpRuntimeSnapshot& snap,
                            const MecpPageUiState& ui) {
    // Adjust click y for page scroll offset so layout math is identical to render
    y += ui.page_scroll_offset;
    const SDL_Color kBlue{38, 112, 255, 255};
    (void)kBlue;

    int cx = kM;
    int cy = kM + kRowH + 4; // skip title row

    // Toolbar
    const int btn_w1 = 60;
    SDL_Rect btn_init = Btn(cx, cy, btn_w1, kBtnH);
    SDL_Rect btn_uninit = Btn(cx + btn_w1 + kBtnGap, cy, btn_w1, kBtnH);
    SDL_Rect btn_query = Btn(cx + (btn_w1 + kBtnGap) * 2, cy, btn_w1, kBtnH);
    cy += kBtnH + kSectionGap;

    if (InRect(x, y, btn_init) && !snap.initialized)
        return {MecpAction::Type::INIT};
    if (InRect(x, y, btn_uninit) && snap.initialized)
        return {MecpAction::Type::UNINIT};
    if (InRect(x, y, btn_query) && snap.initialized)
        return {MecpAction::Type::QUERY_DATA};

    // UpdateConfig
    const int cfg_x = cx + 100;
    const int chk_sz = 16;
    SDL_Rect chk_rect{cfg_x, cy + 5, chk_sz, chk_sz};
    SDL_Rect inp_key = Btn(cfg_x + chk_sz + 70, cy, 160, kInputH);
    SDL_Rect btn_cfg = Btn(cfg_x + chk_sz + 70 + 164, cy, 60, kBtnH);
    cy += kBtnH + kSectionGap;

    if (InRect(x, y, chk_rect)) {
        MecpAction act{MecpAction::Type::UPDATE_CONFIG};
        act.toggle_only = true;
        return act;
    }
    if (InRect(x, y, inp_key))
        return {MecpAction::Type::FOCUS_INPUT, MecpInputField::REQUEST_KEY};
    if (InRect(x, y, btn_cfg) && snap.initialized)
        return {MecpAction::Type::UPDATE_CONFIG};  // toggle_only=false: apply

    // Download Data section
    cy += 4 + kRowH; // separator + header
    SDL_Rect inp_lat = Btn(cx, cy, (width - 3 * kM) / 2, kInputH);
    SDL_Rect inp_lng = Btn(cx + inp_lat.w + kM, cy, inp_lat.w, kInputH);
    cy += kInputH + 4;
    SDL_Rect inp_dl_radius = Btn(cx, cy, (width - 3 * kM) / 2, kInputH);
    cy += kInputH + 4;
    // place type label + coord type button occupy one row height
    const int ct_w = 130;
    SDL_Rect btn_coord_type = Btn(cx + (width - 2 * kM) / 2, cy, ct_w, kBtnH);
    cy += kRowH; // place type + coord type row
    SDL_Rect btn_dl = Btn(cx, cy, 110, kBtnH);
    cy += kBtnH + kSectionGap;

    if (InRect(x, y, inp_lat)) return {MecpAction::Type::FOCUS_INPUT, MecpInputField::LAT};
    if (InRect(x, y, inp_lng)) return {MecpAction::Type::FOCUS_INPUT, MecpInputField::LNG};
    if (InRect(x, y, inp_dl_radius)) return {MecpAction::Type::FOCUS_INPUT, MecpInputField::DOWNLOAD_RADIUS};
    if (InRect(x, y, btn_coord_type)) return {MecpAction::Type::CYCLE_DOWNLOAD_COORD_TYPE};
    if (InRect(x, y, btn_dl) && snap.initialized) return {MecpAction::Type::REQUEST_DATA};

    // Recognize section
    cy += 4 + kRowH; // separator + header
    SDL_Rect rec_lat = Btn(cx, cy, (width - 3 * kM) / 2, kInputH);
    SDL_Rect rec_lng = Btn(cx + rec_lat.w + kM, cy, rec_lat.w, kInputH);
    cy += kInputH + 4;
    SDL_Rect rec_radius = Btn(cx, cy, (width - 3 * kM) / 2, kInputH);
    SDL_Rect rec_poi_r = Btn(cx + rec_radius.w + kM, cy, rec_radius.w, kInputH);
    cy += kInputH + 4;
    cy += kRowH; // place type
    SDL_Rect btn_rec = Btn(cx, cy, 80, kBtnH);
    cy += kBtnH + kSectionGap;

    if (InRect(x, y, rec_lat)) return {MecpAction::Type::FOCUS_INPUT, MecpInputField::RECOGNIZE_LAT};
    if (InRect(x, y, rec_lng)) return {MecpAction::Type::FOCUS_INPUT, MecpInputField::RECOGNIZE_LNG};
    if (InRect(x, y, rec_radius)) return {MecpAction::Type::FOCUS_INPUT, MecpInputField::RECOGNIZE_RADIUS};
    if (InRect(x, y, rec_poi_r)) return {MecpAction::Type::FOCUS_INPUT, MecpInputField::RECOGNIZE_POI_RADIUS};
    if (InRect(x, y, btn_rec) && snap.initialized) return {MecpAction::Type::RECOGNIZE};

    // Datasets section
    cy += 4 + kRowH; // separator + header
    constexpr int kDsVisibleRows = 3;
    const int max_ds_scroll = std::max(0, (int)snap.local_datasets.size() - kDsVisibleRows);
    const int ds_start = std::clamp(ui.dataset_scroll_index, 0, max_ds_scroll);
    const int ds_end = std::min((int)snap.local_datasets.size(), ds_start + kDsVisibleRows);

    for (int i = ds_start; i < ds_end; ++i) {
        SDL_Rect row{cx, cy, width - 2 * kM, kRowH};
        if (InRect(x, y, row)) {
            MecpAction act{MecpAction::Type::SELECT_DATASET};
            act.select_index = i;
            return act;
        }
        cy += kRowH + 2;
    }
    if (snap.local_datasets.empty()) cy += kRowH + 2;

    SDL_Rect btn_del = Btn(cx, cy, 110, kBtnH);
    cy += kBtnH + kSectionGap;

    if (InRect(x, y, btn_del) && snap.initialized && snap.selected_dataset_index >= 0)
        return {MecpAction::Type::DELETE_SELECTED};

    (void)cy;
    (void)height;
    return {};
}

bool HandleMecpTextInput(const char* text, MecpPageUiState& ui) {
    if (!text) return false;
    switch (ui.focused_field) {
    case MecpInputField::LAT:               ui.lat_text += text; return true;
    case MecpInputField::LNG:               ui.lng_text += text; return true;
    case MecpInputField::DOWNLOAD_RADIUS:   ui.download_radius_text += text; return true;
    case MecpInputField::RECOGNIZE_LAT:     ui.rec_lat_text += text; return true;
    case MecpInputField::RECOGNIZE_LNG:     ui.rec_lng_text += text; return true;
    case MecpInputField::RECOGNIZE_RADIUS:  ui.rec_radius_text += text; return true;
    case MecpInputField::RECOGNIZE_POI_RADIUS: ui.rec_poi_radius_text += text; return true;
    case MecpInputField::REQUEST_KEY:       ui.key_text += text; return true;
    default: return false;
    }
}

bool HandleMecpBackspace(MecpPageUiState& ui) {
    auto pop = [](std::string& s) -> bool {
        if (s.empty()) return false;
        s.pop_back();
        return true;
    };
    switch (ui.focused_field) {
    case MecpInputField::LAT:               return pop(ui.lat_text);
    case MecpInputField::LNG:               return pop(ui.lng_text);
    case MecpInputField::DOWNLOAD_RADIUS:   return pop(ui.download_radius_text);
    case MecpInputField::RECOGNIZE_LAT:     return pop(ui.rec_lat_text);
    case MecpInputField::RECOGNIZE_LNG:     return pop(ui.rec_lng_text);
    case MecpInputField::RECOGNIZE_RADIUS:  return pop(ui.rec_radius_text);
    case MecpInputField::RECOGNIZE_POI_RADIUS: return pop(ui.rec_poi_radius_text);
    case MecpInputField::REQUEST_KEY:       return pop(ui.key_text);
    default: return false;
    }
}

int UpdateMecpLogScroll(int mouse_x, int mouse_y, int wheel_y,
                        int current_scroll, int line_count,
                        int width, int height) {
    // log area is lower portion of the panel; use a rough hitbox
    (void)mouse_x; (void)width;
    if (mouse_y < height / 2) return current_scroll;
    const int max_scroll = std::max(0, line_count - 5);
    int next = current_scroll;
    if (wheel_y < 0) next = std::min(max_scroll, next + 1);
    else if (wheel_y > 0) next = std::max(0, next - 1);
    return next;
}

int UpdateMecpDatasetScroll(int mouse_x, int mouse_y, int wheel_y,
                              int current_scroll, int dataset_count,
                              int width, int height) {
    (void)mouse_x; (void)width; (void)height;
    (void)mouse_y;
    const int max_scroll = std::max(0, dataset_count - 3);
    int next = current_scroll;
    if (wheel_y < 0) next = std::min(max_scroll, next + 1);
    else if (wheel_y > 0) next = std::max(0, next - 1);
    return next;
}

int UpdateMecpPageScroll(int wheel_y, int current_offset, int content_height, int view_height) {
    const int max_offset = std::max(0, content_height - view_height);
    int next = current_offset;
    const int step = kRowH * 3;
    if (wheel_y < 0) next = std::min(max_offset, next + step);
    else if (wheel_y > 0) next = std::max(0, next - step);
    return next;
}
