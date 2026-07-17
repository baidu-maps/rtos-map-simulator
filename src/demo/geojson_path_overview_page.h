#pragma once

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

void RenderGeoJsonPathOverviewPage(SDL_Renderer* renderer, TTF_Font* font, int width, int height, const std::string& status);
