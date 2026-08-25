#pragma once

#include <SDL.h>
#include <SDL_ttf.h>
#include <string>

void RenderMultiMapPage(SDL_Renderer* renderer, TTF_Font* font, int width, int height, const std::string& status);
void ShutdownMultiMapDemo();
// Touch dispatch for MultiMap: routes (x,y) to the sub-map that contains the point.
bool MultiMapTouchDown(float x, float y);
bool MultiMapTouchMove(float x, float y);
bool MultiMapTouchUp(float x, float y);
