#include "demo/walking_route_plan_page.h"

#include <SDL.h>
#include <SDL_ttf.h>

#include "app_config.h"

namespace {
void DrawSimpleText(SDL_Renderer* renderer, TTF_Font* font, const std::string& text, int x, int y, SDL_Color color) {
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
} // namespace

void RenderWalkingRoutePlanPage(SDL_Renderer* renderer, TTF_Font* font, int width, int height, const std::string& status,
                                const std::string& title) {
    (void)width;
    (void)height;
    if (!renderer) {
        return;
    }
#if SHOW_DEMO_STATUS_TEXT
    DrawSimpleText(renderer, font, title.c_str(), 16, 14, SDL_Color{255, 255, 255, 255});
    DrawSimpleText(renderer, font, status, 16, 42, SDL_Color{220, 220, 220, 255});
#else
    (void)title;
    (void)status;
#endif
}
