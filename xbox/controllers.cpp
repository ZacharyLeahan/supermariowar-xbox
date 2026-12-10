#include "controllers.h"
#include "GameValues.h"
#include "joystick.h"
#include "sfx.h"
#include <algorithm>
#include <xodk/title/title.hpp>

extern CGameValues game_values;

namespace xbox {
namespace {
    constexpr SDL_Keycode play[] = {JOY_HAT_LEFT, JOY_HAT_RIGHT, JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_SOUTH,
        JOY_HAT_DOWN, JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_WEST, JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_NORTH,
        JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_START, JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_EAST};
    constexpr SDL_Keycode menu[] = {JOY_HAT_UP, JOY_HAT_DOWN, JOY_HAT_LEFT, JOY_HAT_RIGHT,
        JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_SOUTH, JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_EAST,
        JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_WEST, JOY_BUTTON_START + SDL_GAMEPAD_BUTTON_NORTH};
}

void checkResetChord(const SDL_Event& event)
{
    SDL_JoystickID id;
    if (event.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN)
        id = event.jbutton.which;
    else if (event.type == SDL_EVENT_JOYSTICK_AXIS_MOTION)
        id = event.jaxis.which;
    else
        return;
    auto* pad = JoystickManager::instance().handleFor(id);
    if (pad && SDL_GetJoystickButton(pad, SDL_GAMEPAD_BUTTON_BACK) &&
        SDL_GetJoystickButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) &&
        SDL_GetJoystickAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 16384 &&
        SDL_GetJoystickAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 16384) {
        sfx_close();
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        xodk::title::Reboot();
    }
}

void attachController(SDL_JoystickID id)
{
    auto& players = game_values.playerInput.inputControls;
    for (auto* player : players)
        if (player && player->iDevice == id)
            return;

    for (int slot = 0; slot < MAX_PLAYERS; ++slot) {
        if (!players[slot] || players[slot]->iDevice != DEVICE_KEYBOARD_ID)
            continue;
        auto& control = game_values.inputConfiguration[slot][1];
        control.iDevice = id;
        players[slot] = &control;
        return;
    }
}

void setControllerDefaults()
{
    const auto& devices = JoystickManager::instance().openedDevices();
    for (int slot = 0; slot < MAX_PLAYERS; ++slot) {
        auto& bindings = game_values.inputConfiguration[slot][1];
        std::copy_n(play, NUM_KEYS, bindings.inputGameControls[0].keys);
        std::copy_n(menu, NUM_KEYS, bindings.inputGameControls[1].keys);
        const bool human = slot == 0 || slot < static_cast<int>(devices.size());
        game_values.playercontrol[slot] = human ? 1 : (slot == 1 ? 2 : 0);
    }
}

void bindConnectedControllers()
{
    // An empty saved binding group maps every action to the same axis.
    // Restore an unusable group without disturbing the player's other bindings.
    for (auto& player : game_values.inputConfiguration) {
        auto& pad = player[1];
        for (unsigned group = 0; group < 2; ++group) {
            auto& keys = pad.inputGameControls[group].keys;
            if (std::all_of(std::begin(keys), std::end(keys), [](auto key) { return key == 0; }))
                std::copy_n(group == 0 ? play : menu, NUM_KEYS, keys);
        }
    }
    for (const auto& [id, joystick] : JoystickManager::instance().openedDevices())
        attachController(id);
}
}
