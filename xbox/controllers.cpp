#include "controllers.h"
#include "GameValues.h"
#include "joystick.h"
#include "sfx.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include "ResourceManager.h"
#include <xodk/title/title.hpp>

extern CGameValues game_values;
extern CResourceManager* rm;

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

namespace {
    std::array<int, MAX_PLAYERS> ports{0, 1, 2, 3};
    struct MatchPad {
        SDL_JoystickID lastId = 0;
        bool waiting = false;
        bool armed = false;
    };
    std::array<MatchPad, MAX_PLAYERS> matchPads;

    SDL_Joystick* assignedPad(int player)
    {
        const auto* controls = game_values.playerInput.inputControls[player];
        return controls ? JoystickManager::instance().handleFor(controls->iDevice) : nullptr;
    }

    // Keep a one-to-one reservation, including empty ports. An explicit Controls
    // menu assignment takes precedence over the default player-to-port order.
    void rememberPorts()
    {
        for (int player = 0; player < MAX_PLAYERS; ++player) {
            if (auto* pad = assignedPad(player)) {
                const int port = SDL_GetJoystickPlayerIndex(pad);
                auto owner = std::find(ports.begin(), ports.end(), port);
                if (owner != ports.end())
                    std::swap(ports[player], *owner);
            }
        }
    }
}

void attachController(SDL_JoystickID id)
{
    rememberPorts();
    auto& players = game_values.playerInput.inputControls;
    for (auto* player : players)
        if (player && player->iDevice == id)
            return;

    const int port = SDL_GetJoystickPlayerIndexForID(id);
    auto owner = std::find(ports.begin(), ports.end(), port);
    if (owner == ports.end())
        return;
    const auto slot = owner - ports.begin();
    auto& control = game_values.inputConfiguration[slot][1];
    control.iDevice = id;
    players[slot] = &control;
}

bool controllerConnected(int player)
{
    auto* pad = assignedPad(player);
    return pad && SDL_JoystickConnected(pad);
}

void beginMatchRecovery()
{
    rememberPorts();
    matchPads = {};
    for (int i = 0; i < MAX_PLAYERS; ++i)
        if (auto* pad = assignedPad(i))
            matchPads[i].lastId = SDL_GetJoystickID(pad);
}

bool checkMatchRecovery()
{
    bool recovering = false;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
        if (game_values.playercontrol[i] != 1 ||
            (game_values.singleplayermode >= 0 && game_values.singleplayermode != i))
            continue;
        auto& state = matchPads[i];
        auto* pad = assignedPad(i);
        const auto id = pad && SDL_JoystickConnected(pad) ? SDL_GetJoystickID(pad) : 0;
        if (!id || id != state.lastId) {
            state.waiting = true;
            state.armed = false;
        }
        state.lastId = id;
        if (!state.waiting)
            continue;
        recovering = true;
        if (!id)
            continue;
        const bool down = SDL_GetJoystickButton(pad, SDL_GAMEPAD_BUTTON_SOUTH) ||
                          SDL_GetJoystickButton(pad, SDL_GAMEPAD_BUTTON_START);
        if (!down)
            state.armed = true;
        else if (state.armed)
            state.waiting = false;
    }
    if (!recovering)
        return false;

    game_values.playerInput.ResetKeys();
    rm->spr_dialog.draw(224, 176);
    rm->menu_font_small.drawCentered(320, 193, "Game Paused");
    int y = 216;
    for (int i = 0; i < MAX_PLAYERS; ++i) {
        if (!matchPads[i].waiting)
            continue;
        char message[40];
        if (matchPads[i].lastId)
            std::snprintf(message, sizeof(message), "P%d: Press A or Start", i + 1);
        else
            std::snprintf(message, sizeof(message), "P%d: Connect port %d", i + 1, ports[i] + 1);
        rm->menu_font_small.drawCentered(320, y, message);
        y += 16;
    }
    // Consume the frame of the final confirmation as well.
    return true;
}

void setControllerDefaults()
{
    const auto& devices = JoystickManager::instance().openedDevices();
    std::array<bool, MAX_PLAYERS> connected{};
    for (const auto& [id, pad] : devices) {
        const int port = SDL_GetJoystickPlayerIndex(pad);
        if (port >= 0 && port < MAX_PLAYERS)
            connected[port] = true;
    }
    if (std::none_of(connected.begin(), connected.end(), [](bool present) { return present; }))
        connected[0] = true;
    const auto bot = std::count(connected.begin(), connected.end(), true) == 1
        ? std::find(connected.begin(), connected.end(), false) : connected.end();
    for (int slot = 0; slot < MAX_PLAYERS; ++slot) {
        auto& bindings = game_values.inputConfiguration[slot][1];
        std::copy_n(play, NUM_KEYS, bindings.inputGameControls[0].keys);
        std::copy_n(menu, NUM_KEYS, bindings.inputGameControls[1].keys);
        game_values.playercontrol[slot] = connected[slot] ? 1 : (connected.begin() + slot == bot ? 2 : 0);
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
