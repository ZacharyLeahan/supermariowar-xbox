#pragma once

#include <SDL3/SDL_events.h>

namespace xbox {
void checkResetChord(const SDL_Event& event);
void setControllerDefaults();
void bindConnectedControllers();
void attachController(SDL_JoystickID id);
}
