#pragma once

#include "core/input.hpp"
#include "core/timer.hpp"
#include "core/window.hpp"
#include "game/player.hpp"
#include "gfx/hud_renderer.hpp"
#include "gfx/shader.hpp"
#include "scene/camera.hpp"
#include "scene/world.hpp"

/// Top-level 3D game coordinator owning subsystems and running the fixed-timestep loop.
class Game {
public:
    bool init();
    void run();
    void shutdown();

private:
    void process_events();
    void update(float dt);
    void render();

    Window m_window;
    InputManager m_input;
    FrameTimer m_timer{1.0f / 60.0f};

    Shader m_litShader;
    HudRenderer m_hud;

    Camera m_camera;
    World m_world;
    Player m_player;

    bool m_running = false;
    int m_smokeFramesRemaining = -1;
};
