#pragma once

#include "reverse_geocode_runtime.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

struct ReverseGeocodeAction {
    enum class Type {
        NONE = 0,
        FOCUS_LAT,
        FOCUS_LON,
        CONFIRM,
    };
    Type type{Type::NONE};
};

struct ReverseGeocodeUiState {
    bool lat_input_focused{false};
    bool lon_input_focused{false};
    std::string lat_text{"34.219722"};
    std::string lon_text{"108.959444"};
    int body_scroll_index{0};
};

void RenderReverseGeocodePage(SDL_Renderer* renderer,
                              TTF_Font* font,
                              int width,
                              int height,
                              const ReverseGeocodeRuntimeSnapshot& snapshot,
                              ReverseGeocodeUiState& ui_state);

ReverseGeocodeAction HandleReverseGeocodeClick(int x,
                                               int y,
                                               int width,
                                               int height,
                                               const ReverseGeocodeRuntimeSnapshot& snapshot,
                                               ReverseGeocodeUiState& ui_state);

int UpdateReverseGeocodeScroll(int mouse_x,
                               int mouse_y,
                               int wheel_y,
                               int current_scroll,
                               int body_line_count,
                               int width,
                               int height);

bool HandleReverseGeocodeTextInput(const char* text, ReverseGeocodeUiState& ui_state);
bool HandleReverseGeocodeBackspace(ReverseGeocodeUiState& ui_state);
