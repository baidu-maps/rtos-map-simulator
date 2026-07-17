#pragma once

#include <string>

struct SDL_Renderer;
struct TTF_Font;

void RenderWalkingRoutePlanPage(SDL_Renderer* renderer, TTF_Font* font, int width, int height, const std::string& status,
                                const std::string& title = "WalkingRoutePlan");
