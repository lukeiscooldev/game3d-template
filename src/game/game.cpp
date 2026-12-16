#include "game/game.hpp"
#include "core/gl_api.hpp"

#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <glm/glm.hpp>

bool Game::init() {
    if (!m_window.init("C++ 3D Game Template (1st/3rd Person + Touch)", 1280, 720)) {
        return false;
    }

    if (!m_litShader.load_from_files("shaders/lit_3d.vert", "shaders/lit_3d.frag", m_window.is_gles())) {
        return false;
    }

    if (!m_hud.init(m_window.is_gles())) {
        return false;
    }

    m_world.init();
    m_player.init({0.0f, 1.0f, 4.0f});
    m_camera.set_mode(CameraMode::ThirdPerson);

    gl::Enable(GL_DEPTH_TEST);
    gl::DepthFunc(GL_LESS);
    gl::Enable(GL_CULL_FACE);
    gl::CullFace(GL_BACK);
    gl::FrontFace(GL_CCW);

    // Optional automated smoke test exit after N rendered frames
    if (const char* smokeEnv = std::getenv("GAME_SMOKE_FRAMES")) {
        m_smokeFramesRemaining = std::atoi(smokeEnv);
    }

    std::printf("Controls:\n"
                "  Desktop : WASD move | Space jump | Shift sprint | V toggle 1st/3rd person\n"
                "            Tab or Right-Click capture/release mouse | T toggle Touch HUD | R reset\n"
                "  Touch   : Left stick move | Right drag look | JUMP / SPRINT / CAM buttons\n");

    m_running = true;
    return true;
}

void Game::process_events() {
    m_input.begin_frame(m_window.width(), m_window.height());

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_WINDOWEVENT &&
            (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
             ev.window.event == SDL_WINDOWEVENT_RESIZED)) {
            m_window.handle_resize(ev.window.data1, ev.window.data2);
        }
        m_input.process_event(ev);
    }

    if (m_input.quit_requested()) {
        m_running = false;
    }
}

void Game::update(float dt) {
    if (m_input.toggle_camera_pressed()) {
        m_camera.toggle_mode();
    }

    if (m_input.reset_player_pressed()) {
        m_player.reset();
        m_world.reset_collectibles();
    }

    m_player.handle_look(m_input, m_camera);

    while (m_timer.consume_fixed_step()) {
        m_player.fixed_update(m_input, m_camera, m_world, m_timer.fixed_step());
    }

    m_world.update(m_timer.elapsed(), dt);
    m_camera.update(m_player.eye_position(), dt, m_world.solid_colliders());
}

void Game::render() {
    const glm::vec3 skyFog(0.56f, 0.74f, 0.90f);
    gl::ClearColor(skyFog.r, skyFog.g, skyFog.b, 1.0f);
    gl::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_litShader.use();
    m_litShader.set_mat4("uView", m_camera.view_matrix());
    m_litShader.set_mat4("uProj", m_camera.projection_matrix(m_window.aspect(), 70.0f));
    m_litShader.set_vec3("uCameraPos", m_camera.position());
    m_litShader.set_vec3("uSunDir", glm::normalize(glm::vec3(-0.45f, -0.85f, -0.35f)));
    m_litShader.set_vec3("uSunColor", {1.0f, 0.96f, 0.88f});
    m_litShader.set_vec3("uSkyColor", {0.55f, 0.75f, 0.95f});
    m_litShader.set_vec3("uGroundColor", {0.28f, 0.25f, 0.22f});
    m_litShader.set_vec3("uFogColor", skyFog);
    m_litShader.set_float("uFogStart", 28.0f);
    m_litShader.set_float("uFogEnd", 78.0f);

    m_world.render(m_litShader);

    if (!m_camera.is_first_person()) {
        m_player.render_third_person(m_litShader, m_world);
    }

    m_hud.render(m_window.width(),
                 m_window.height(),
                 m_input.touch_hud(),
                 m_camera.is_first_person(),
                 m_world.collected_count(),
                 m_world.total_collectibles());

    m_window.swap_buffers();
}

void Game::run() {
    while (m_running) {
        const float dt = m_timer.tick();
        process_events();
        update(dt);
        render();

        if (m_smokeFramesRemaining > 0) {
            --m_smokeFramesRemaining;
            if (m_smokeFramesRemaining == 0) {
                m_running = false;
            }
        }
    }
}

void Game::shutdown() {
    m_world.destroy();
    m_hud.destroy();
    m_litShader.destroy();
    m_window.shutdown();
}
