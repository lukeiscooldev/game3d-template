#pragma once

#include <SDL.h>
#include <cstdint>
#include <glm/vec2.hpp>
#include <unordered_map>

struct TouchButtonLayout {
    glm::vec2 center{0.0f};
    float radius = 40.0f;
    bool pressed = false;
    bool justPressed = false;
};

struct VirtualJoystickLayout {
    glm::vec2 restCenter{0.0f};
    glm::vec2 activeCenter{0.0f};
    glm::vec2 knobPos{0.0f};
    float outerRadius = 72.0f;
    float knobRadius = 28.0f;
    bool active = false;
    glm::vec2 value{0.0f}; // x: [-1, 1] right, y: [-1, 1] forward
};

struct TouchHudState {
    bool visible = true;
    VirtualJoystickLayout joystick;
    TouchButtonLayout jumpButton;
    TouchButtonLayout sprintButton;
    TouchButtonLayout camButton;
};

/// Unified input manager supporting keyboard, relative mouse look,
/// and multi-touch virtual joystick + drag-look + action buttons.
class InputManager {
public:
    void begin_frame(int screenWidth, int screenHeight);
    void process_event(const SDL_Event& event);

    // Unified gameplay queries (keyboard + mouse + touch combined)
    glm::vec2 move_axis() const;
    glm::vec2 look_delta() const { return m_lookDelta; }
    bool jump_pressed() const;
    bool jump_held() const;
    bool sprint_held() const;
    bool toggle_camera_pressed() const;
    bool reset_player_pressed() const;
    bool quit_requested() const { return m_quitRequested; }

    bool mouse_captured() const { return m_mouseCaptured; }
    void set_mouse_captured(bool captured);

    bool touch_hud_visible() const { return m_touchHud.visible; }
    void set_touch_hud_visible(bool visible) { m_touchHud.visible = visible; }
    const TouchHudState& touch_hud() const { return m_touchHud; }

private:
    enum class PointerRole {
        None,
        Joystick,
        Look,
        JumpBtn,
        SprintBtn,
        CamBtn
    };

    struct ActivePointer {
        PointerRole role = PointerRole::None;
        glm::vec2 pos{0.0f};
        glm::vec2 lastPos{0.0f};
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
    bool m_toggleCamKeyJustPressed = false;
    bool m_resetKeyJustPressed = false;
    bool m_quitRequested = false;

    bool m_mouseCaptured = false;
    glm::vec2 m_lookDelta{0.0f};

    TouchHudState m_touchHud;
    std::unordered_map<int64_t, ActivePointer> m_pointers;
    static constexpr int64_t kMousePointerId = -1001;
};
