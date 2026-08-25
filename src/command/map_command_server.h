#pragma once

#include <SDL.h>

#include <string>

struct MapCommandServerConfig {
    std::string socket_path{"/tmp/mapapp_demo_control.sock"};
};

bool StartMapCommandServer(const MapCommandServerConfig& config = {});
void StopMapCommandServer();
bool HandleMapCommandEvent(const SDL_Event& event, bool& should_quit, SDL_Renderer* renderer = nullptr);
void CapturePendingMapScreenshotCommand(SDL_Renderer* renderer);
void CompleteCapturedMapScreenshotCommand();
