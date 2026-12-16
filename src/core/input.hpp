#pragma once

#include <SDL.h>
#include <cstdint>
#include <glm/vec2.hpp>
#include <unordered_map>

struct TouchButtonLayout {
    glm::vec2 center{0.0f};
    float radius = 36.0f;
    bool pressed = false;
    bool justPressed = false;
};

struct VirtualJoystickLayout {
    glm::vec2 restCenter{0.0f};
    glm::vec2 activeCenter{0.0f};
    glm::vec2 knobPos{0.0f};
    float outerRadius = 70.0f;
    float knobRadius = 26.0f;
    bool active = false;
    glm::vec2 value{0.0f};
};

struct TouchHudState {
    bool visible = true;
    VirtualJoystickLayout joystick;
    TouchButtonLayout fireButton;
    TouchButtonLayout jumpButton;
    TouchButtonLayout reloadButton;
    TouchButtonLayout sprintButton;
    TouchButtonLayout camButton;
    TouchButtonLayout wheelButton;
    glm::vec2 menuBtnMin{158.0f, 18.0f};
    glm::vec2 menuBtnMax{242.0f, 52.0f};
    glm::vec2 weaponCardMin{0.0f};
    glm::vec2 weaponCardMax{0.0f};
};

/// Unified input manager supporting Menu UI, desktop FPS/TPS controls,
/// GTA weapon wheel selection, and multi-touch virtual controls.
class InputManager {
public:
    void begin_frame(int screenWidth, int screenHeight, bool uiMode);
    void process_event(const SDL_Event& event, bool uiMode);

    // Gameplay queries
    glm::vec2 move_axis() const;
    glm::vec2 look_delta() const { return m_lookDelta; }
    bool jump_pressed() const;
    bool sprint_held() const;
    bool fire_pressed() const;
    bool fire_held() const;
    bool reload_pressed() const;
    bool toggle_camera_pressed() const;
    bool pause_pressed() const;
    bool quit_requested() const { return m_quitRequested; }

    int selected_weapon_slot() const { return m_selectedWeaponSlot; }
    int weapon_cycle_delta() const { return m_weaponCycleDelta; }
    bool weapon_wheel_held() const;
    glm::vec2 weapon_wheel_cursor() const { return m_wheelCursor; }

    // Menu UI queries
    glm::vec2 ui_pointer_pos() const { return m_uiPointerPos; }
    bool ui_tap_pressed() const { return m_uiTapPressed; }
    bool ui_up_pressed() const { return m_uiUpPressed; }
    bool ui_down_pressed() const { return m_uiDownPressed; }
    bool ui_activate_pressed() const { return m_uiActivatePressed; }

    bool mouse_captured() const { return m_mouseCaptured; }
    void set_mouse_captured(bool captured);

    bool touch_hud_visible() const { return m_touchHud.visible; }
    void set_touch_hud_visible(bool visible) { m_touchHud.visible = visible; }
    const TouchHudState& touch_hud() const { return m_touchHud; }

    void clear_active_pointers();

private:
    enum class PointerRole {
        None,
        Joystick,
        Look,
        FireBtn,
        JumpBtn,
        ReloadBtn,
        SprintBtn,
        CamBtn,
        WheelBtn
    };

    struct ActivePointer {
        PointerRole role = PointerRole::None;
        glm::vec2 pos{0.0f};
    };

    void update_layout(int screenWidth, int screenHeight);
    void handle_pointer_down(int64_t id, glm::vec2 px);
    void handle_pointer_move(int64_t id, glm::vec2 px);
    void handle_pointer_up(int64_t id);
    glm::vec2 normalized_to_pixels(float nx, float ny) const;

    int m_screenWidth = 1280;
    int m_screenHeight = 720;

    const uint8_t* m_keyState = nullptr;
    bool m_jumpKeyJustPressed = false;
    bool m_reloadKeyJustPressed = false;
    bool m_toggleCamKeyJustPressed = false;
    bool m_pauseKeyJustPressed = false;
    bool m_quitRequested = false;

    bool m_mouseFireHeld = false;
    bool m_mouseFireJustPressed = false;
    int m_selectedWeaponSlot = -1;
    int m_weaponCycleDelta = 0;
    glm::vec2 m_wheelCursor{0.0f, -120.0f};

    bool m_mouseCaptured = false;
    glm::vec2 m_lookDelta{0.0f};

    glm::vec2 m_uiPointerPos{0.0f};
    bool m_uiTapPressed = false;
    bool m_uiUpPressed = false;
    bool m_uiDownPressed = false;
    bool m_uiActivatePressed = false;

    bool m_menuButtonJustPressed = false;

    TouchHudState m_touchHud;
    std::unordered_map<int64_t, ActivePointer> m_pointers;
    static constexpr int64_t kMousePointerId = -1001;
};
