#include "game/game.hpp"
#include "core/gl_api.hpp"

#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <glm/glm.hpp>

namespace {
constexpr float kPi = 3.14159265359f;
constexpr float kTwoPi = 6.28318530718f;
}

bool Game::init() {
    if (!m_window.init("C++ 3D Sandbox (GTA Weapons, Physics & Touch)", 1280, 720)) {
        return false;
    }

    if (!m_litShader.load_from_files("shaders/lit_3d.vert", "shaders/lit_3d.frag", m_window.is_gles())) {
        return false;
    }

    if (!m_hud.init(m_window.is_gles())) {
        return false;
    }

    m_world.init();
    m_player.init(m_world.spawn_point());
    m_camera.set_mode(CameraMode::ThirdPerson);

    gl::Enable(GL_DEPTH_TEST);
    gl::DepthFunc(GL_LESS);
    gl::Enable(GL_CULL_FACE);
    gl::CullFace(GL_BACK);
    gl::FrontFace(GL_CCW);

    if (const char* smokeEnv = std::getenv("GAME_SMOKE_FRAMES")) {
        m_smokeFramesRemaining = std::atoi(smokeEnv);
    }

    std::printf("Controls:\n"
                "  Desktop : WASD move | Space jump | Shift sprint | LMB fire | R reload\n"
                "            1-6 / Wheel / E switch weapon | Hold Q weapon wheel\n"
                "            V toggle 1st/3rd person | Tab / RMB mouse capture | T touch HUD | Esc menu\n"
                "  Touch   : Left stick move | Right drag look | FIRE / JUMP / REL / RUN / 1P-3P / WEAP\n");

    m_running = true;
    return true;
}

void Game::enter_gameplay(bool resetWorld) {
    if (resetWorld) {
        m_world.load_map(m_world.current_map());
        m_player.reset(m_world.spawn_point(), true);
    }
    m_state = GameState::Playing;
    m_input.clear_active_pointers();
    if (!m_input.touch_hud_visible()) {
        m_input.set_mouse_captured(true);
    }
}

void Game::build_menu_buttons(std::vector<MenuButtonItem>& outButtons) const {
    outButtons.clear();

    const float w = static_cast<float>(m_window.width());
    const float h = static_cast<float>(m_window.height());
    const float btnW = std::min(380.0f, w * 0.72f);
    const float btnH = 44.0f;
    const float gap = 10.0f;

    const std::string mapName = (m_world.current_map() == MapId::TestArena)
        ? "MAP: TEST ARENA"
        : "MAP: DOWNTOWN CITY";
    const std::string viewName = m_camera.is_first_person()
        ? "VIEW: 1ST PERSON"
        : "VIEW: 3RD PERSON";
    const std::string touchName = m_input.touch_hud_visible()
        ? "TOUCH HUD: ON"
        : "TOUCH HUD: OFF";

    std::vector<std::pair<std::string, bool>> defs;
    if (m_state == GameState::MainMenu) {
        defs = {
            {"PLAY GAME", true},
            {mapName, false},
            {viewName, false},
            {touchName, false},
            {"QUIT", false},
        };
    } else {
        defs = {
            {"RESUME", true},
            {mapName, false},
            {"RESET WORLD", false},
            {viewName, false},
            {touchName, false},
            {"MAIN MENU", false},
        };
    }

    const float totalH = static_cast<float>(defs.size()) * btnH +
                         static_cast<float>(defs.size() - 1) * gap;
    const float startY = std::max(130.0f, (h - totalH) * 0.5f + 24.0f);
    const float left = (w - btnW) * 0.5f;

    for (size_t i = 0; i < defs.size(); ++i) {
        const float y0 = startY + static_cast<float>(i) * (btnH + gap);
        MenuButtonItem item;
        item.label = defs[i].first;
        item.minPt = {left, y0};
        item.maxPt = {left + btnW, y0 + btnH};
        item.accent = defs[i].second;
        item.hovered = (static_cast<int>(i) == m_menuSelectedIndex);
        outButtons.push_back(std::move(item));
    }
}

void Game::activate_menu_item(int index) {
    if (m_state == GameState::MainMenu) {
        switch (index) {
        case 0: // PLAY
            enter_gameplay(false);
            break;
        case 1: { // MAP
            const MapId next = (m_world.current_map() == MapId::TestArena)
                ? MapId::DowntownCity
                : MapId::TestArena;
            m_world.load_map(next);
            m_player.reset(m_world.spawn_point(), true);
            break;
        }
        case 2: // VIEW
            m_camera.toggle_mode();
            break;
        case 3: // TOUCH HUD
            m_input.set_touch_hud_visible(!m_input.touch_hud_visible());
            break;
        case 4: // QUIT
            m_running = false;
            break;
        default:
            break;
        }
    } else if (m_state == GameState::Paused) {
        switch (index) {
        case 0: // RESUME
            enter_gameplay(false);
            break;
        case 1: { // SWITCH MAP
            const MapId next = (m_world.current_map() == MapId::TestArena)
                ? MapId::DowntownCity
                : MapId::TestArena;
            m_world.load_map(next);
            m_player.reset(m_world.spawn_point(), false);
            enter_gameplay(false);
            break;
        }
        case 2: // RESET WORLD
            enter_gameplay(true);
            break;
        case 3: // VIEW
            m_camera.toggle_mode();
            break;
        case 4: // TOUCH HUD
            m_input.set_touch_hud_visible(!m_input.touch_hud_visible());
            break;
        case 5: // MAIN MENU
            m_state = GameState::MainMenu;
            m_menuSelectedIndex = 0;
            m_input.set_mouse_captured(false);
            break;
        default:
            break;
        }
    }
}

void Game::handle_menu_input(const std::vector<MenuButtonItem>& buttons) {
    if (buttons.empty()) return;

    const int count = static_cast<int>(buttons.size());
    if (m_menuSelectedIndex >= count) m_menuSelectedIndex = 0;

    if (m_input.ui_up_pressed()) {
        m_menuSelectedIndex = (m_menuSelectedIndex - 1 + count) % count;
    }
    if (m_input.ui_down_pressed()) {
        m_menuSelectedIndex = (m_menuSelectedIndex + 1) % count;
    }

    const glm::vec2 ptr = m_input.ui_pointer_pos();
    for (int i = 0; i < count; ++i) {
        const auto& b = buttons[static_cast<size_t>(i)];
        if (ptr.x >= b.minPt.x && ptr.x <= b.maxPt.x &&
            ptr.y >= b.minPt.y && ptr.y <= b.maxPt.y) {
            m_menuSelectedIndex = i;
            if (m_input.ui_tap_pressed()) {
                activate_menu_item(i);
                return;
            }
        }
    }

    if (m_input.ui_activate_pressed()) {
        activate_menu_item(m_menuSelectedIndex);
        return;
    }

    if (m_state == GameState::Paused && m_input.pause_pressed()) {
        enter_gameplay(false);
    }
}

void Game::process_events() {
    const bool uiMode = (m_state != GameState::Playing);
    m_input.begin_frame(m_window.width(), m_window.height(), uiMode);

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_WINDOWEVENT &&
            (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
             ev.window.event == SDL_WINDOWEVENT_RESIZED)) {
            m_window.handle_resize(ev.window.data1, ev.window.data2);
        }
        m_input.process_event(ev, uiMode);
    }

    if (m_input.quit_requested()) {
        m_running = false;
    }
}

void Game::update(float dt) {
    if (m_state != GameState::Playing) {
        std::vector<MenuButtonItem> buttons;
        build_menu_buttons(buttons);
        handle_menu_input(buttons);

        float dummyDmg = 0.0f;
        glm::vec3 dummyKb(0.0f);
        m_world.update(m_timer.elapsed(), dt, m_player.position(), 0, dummyDmg, dummyKb);
        if (m_state == GameState::MainMenu) {
            m_camera.update_menu_orbit({0.0f, 3.0f, -8.0f}, m_timer.elapsed(), 34.0f, 16.0f);
        }
        return;
    }

    if (m_input.pause_pressed()) {
        m_state = GameState::Paused;
        m_menuSelectedIndex = 0;
        m_input.set_mouse_captured(false);
        m_input.clear_active_pointers();
        return;
    }

    if (m_input.toggle_camera_pressed()) {
        m_camera.toggle_mode();
    }

    // GTA Weapon Wheel handling
    const bool wheelOpen = m_input.weapon_wheel_held();
    if (wheelOpen) {
        const glm::vec2 wc = m_input.weapon_wheel_cursor();
        if (glm::length(wc) > 10.0f) {
            float ang = std::atan2(wc.y, wc.x) + kPi * 0.5f;
            ang = std::fmod(ang + kTwoPi, kTwoPi);
            const float sliceSpan = kTwoPi / static_cast<float>(kWeaponCount);
            m_wheelSelectedSlot = static_cast<int>((ang + sliceSpan * 0.5f) / sliceSpan) % kWeaponCount;
        }
    } else if (m_wheelWasOpen) {
        m_player.weapons().select(static_cast<WeaponId>(m_wheelSelectedSlot));
    } else {
        m_wheelSelectedSlot = static_cast<int>(m_player.weapons().current);
    }
    m_wheelWasOpen = wheelOpen;

    if (!wheelOpen) {
        m_player.handle_look(m_input, m_camera);
    }

    const float worldDt = wheelOpen ? dt * 0.25f : dt;
    while (m_timer.consume_fixed_step()) {
        const float step = wheelOpen ? (m_timer.fixed_step() * 0.25f) : m_timer.fixed_step();
        if (!wheelOpen) {
            m_player.fixed_update(m_input, m_camera, m_world, step);
        }
        float playerDmg = 0.0f;
        glm::vec3 playerKb(0.0f);
        m_world.update(m_timer.elapsed(), step, m_player.position(),
                       m_player.wanted_stars(), playerDmg, playerKb);
        if (playerDmg > 0.0f || glm::length(playerKb) > 0.01f) {
            m_player.apply_external_damage(playerDmg, playerKb);
        }
    }

    m_camera.update(m_player.eye_position(), worldDt, m_world.solid_colliders());
}

void Game::render() {
    const bool isCity = (m_world.current_map() == MapId::DowntownCity);
    const glm::vec3 skyFog = isCity ? glm::vec3(0.58f, 0.72f, 0.86f) : glm::vec3(0.54f, 0.74f, 0.90f);
    gl::ClearColor(skyFog.r, skyFog.g, skyFog.b, 1.0f);
    gl::Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_litShader.use();
    m_litShader.set_mat4("uView", m_camera.view_matrix());
    m_litShader.set_mat4("uProj", m_camera.projection_matrix(m_window.aspect(), 72.0f));
    m_litShader.set_vec3("uCameraPos", m_camera.position());
    m_litShader.set_vec3("uSunDir", glm::normalize(glm::vec3(-0.45f, -0.85f, -0.35f)));
    m_litShader.set_vec3("uSunColor", {1.0f, 0.96f, 0.88f});
    m_litShader.set_vec3("uSkyColor", {0.55f, 0.75f, 0.95f});
    m_litShader.set_vec3("uGroundColor", {0.28f, 0.25f, 0.22f});
    m_litShader.set_vec3("uFogColor", skyFog);
    m_litShader.set_float("uFogStart", 38.0f);
    m_litShader.set_float("uFogEnd", 115.0f);

    m_world.render(m_litShader);

    if (m_state != GameState::MainMenu) {
        if (!m_camera.is_first_person()) {
            m_player.render_third_person(m_litShader, m_world);
        } else {
            // Draw 1st-person viewmodel with fresh depth clear so weapon never clips walls
            gl::Clear(GL_DEPTH_BUFFER_BIT);
            m_player.render_first_person_viewmodel(m_litShader, m_camera, m_world);
        }
    }

    if (m_state == GameState::MainMenu) {
        std::vector<MenuButtonItem> buttons;
        build_menu_buttons(buttons);
        const glm::vec2 ptr = m_input.ui_pointer_pos();
        for (auto& b : buttons) {
            if (ptr.x >= b.minPt.x && ptr.x <= b.maxPt.x &&
                ptr.y >= b.minPt.y && ptr.y <= b.maxPt.y) {
                b.hovered = true;
            }
        }
        m_hud.render_menu(m_window.width(),
                          m_window.height(),
                          "SANDBOX 3D",
                          "C++ OPENGL // GTA-STYLE ARENA & CITY",
                          buttons,
                          "TAP OR CLICK AN OPTION // WASD + SPACE + LMB + Q WHEEL");
    } else if (m_state == GameState::Paused) {
        std::vector<MenuButtonItem> buttons;
        build_menu_buttons(buttons);
        const glm::vec2 ptr = m_input.ui_pointer_pos();
        for (auto& b : buttons) {
            if (ptr.x >= b.minPt.x && ptr.x <= b.maxPt.x &&
                ptr.y >= b.minPt.y && ptr.y <= b.maxPt.y) {
                b.hovered = true;
            }
        }
        m_hud.render_menu(m_window.width(),
                          m_window.height(),
                          "PAUSED",
                          m_world.current_map() == MapId::TestArena ? "MAP: TEST ARENA" : "MAP: DOWNTOWN CITY",
                          buttons,
                          "ESC OR RESUME TO CONTINUE");
    } else {
        m_hud.render_gameplay_hud(m_window.width(),
                                  m_window.height(),
                                  m_input.touch_hud(),
                                  m_player,
                                  m_world,
                                  m_camera.is_first_person(),
                                  m_camera.yaw_deg(),
                                  m_input.weapon_wheel_held(),
                                  m_wheelSelectedSlot);
    }

    m_window.swap_buffers();
}

void Game::run() {
    while (m_running) {
        const float dt = m_timer.tick();
        process_events();
        update(dt);
        render();

        if (m_smokeFramesRemaining > 0) {
            if (m_smokeFramesRemaining == 3 && m_state == GameState::MainMenu) {
                // Exercise gameplay + GTA HUD + Downtown City during automated smoke test
                m_world.load_map(MapId::DowntownCity);
                m_player.reset(m_world.spawn_point(), true);
                m_state = GameState::Playing;
            }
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
