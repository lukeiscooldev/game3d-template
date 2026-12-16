#pragma once

#include "core/input.hpp"
#include "core/timer.hpp"
#include "core/window.hpp"
#include "game/player.hpp"
#include "gfx/hud_renderer.hpp"
#include "gfx/shader.hpp"
#include "scene/camera.hpp"
#include "scene/world.hpp"
#include <vector>

enum class GameState {
    MainMenu,
    Playing,
    Paused
};

/// Top-level 3D game coordinator owning subsystems, menus, and fixed-timestep loop.
class Game {
public:
    bool init();
    void run();
    void shutdown();

private:
    void process_events();
    void update(float dt);
    void render();

    void build_menu_buttons(std::vector<MenuButtonItem>& outButtons) const;
    void handle_menu_input(const std::vector<MenuButtonItem>& buttons);
    void activate_menu_item(int index);
    void enter_gameplay(bool resetWorld);

    Window m_window;
    InputManager m_input;
    FrameTimer m_timer{1.0f / 60.0f};

    Shader m_litShader;
    HudRenderer m_hud;

    Camera m_camera;
    World m_world;
    Player m_player;

    GameState m_state = GameState::MainMenu;
    int m_menuSelectedIndex = 0;
    bool m_wheelWasOpen = false;
    int m_wheelSelectedSlot = 1;

    bool m_running = false;
    int m_smokeFramesRemaining = -1;
};
