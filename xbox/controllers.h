#pragma once

#include <SDL3/SDL_events.h>

namespace xbox {
void checkResetChord(const SDL_Event& event);
void beginMatchRecovery();
bool checkMatchRecovery();
bool controllerConnected(int player);
void drawControllerIndicator(int centerX, int top, bool connected);
void setControllerDefaults();
void bindConnectedControllers();
void attachController(SDL_JoystickID id);
}
