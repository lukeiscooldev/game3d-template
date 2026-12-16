#include "core/input.hpp"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>

namespace {

bool point_in_circle(const glm::vec2& p, const glm::vec2& center, float radius) {
    const glm::vec2 d = p - center;
    return glm::dot(d, d) <= radius * radius;
}

} // namespace

void InputManager::update_layout(int screenWidth, int screenHeight) {
    m_screenWidth = std::max(1, screenWidth);
    m_screenHeight = std::max(1, screenHeight);

    const float minDim = static_cast<float>(std::min(m_screenWidth, m_screenHeight));
    const float scale = std::clamp(minDim / 720.0f, 0.70f, 1.50f);

    auto& joy = m_touchHud.joystick;
    joy.outerRadius = 74.0f * scale;
    joy.knobRadius = 28.0f * scale;
    const float margin = 46.0f * scale;
    joy.restCenter = glm::vec2(margin + joy.outerRadius,
                               static_cast<float>(m_screenHeight) - margin - joy.outerRadius);
    if (!joy.active) {
        joy.activeCenter = joy.restCenter;
        joy.knobPos = joy.restCenter;
        joy.value = glm::vec2(0.0f);
    }

    auto& jump = m_touchHud.jumpButton;
    jump.radius = 44.0f * scale;
    jump.center = glm::vec2(static_cast<float>(m_screenWidth) - margin - jump.radius,
                            static_cast<float>(m_screenHeight) - margin - jump.radius);

    auto& sprint = m_touchHud.sprintButton;
    sprint.radius = 34.0f * scale;
    sprint.center = glm::vec2(jump.center.x - jump.radius - sprint.radius - 22.0f * scale,
                              jump.center.y + 10.0f * scale);

    auto& cam = m_touchHud.camButton;
    cam.radius = 32.0f * scale;
    cam.center = glm::vec2(jump.center.x + 6.0f * scale,
                           jump.center.y - jump.radius - cam.radius - 24.0f * scale);
}

void InputManager::begin_frame(int screenWidth, int screenHeight) {
    m_keyState = SDL_GetKeyboardState(nullptr);
    m_lookDelta = glm::vec2(0.0f);
    m_jumpKeyJustPressed = false;
    m_toggleCamKeyJustPressed = false;
    m_resetKeyJustPressed = false;
    m_touchHud.jumpButton.justPressed = false;
    m_touchHud.sprintButton.justPressed = false;
    m_touchHud.camButton.justPressed = false;

    update_layout(screenWidth, screenHeight);
}

glm::vec2 InputManager::normalized_to_pixels(float nx, float ny) const {
    return glm::vec2(nx * static_cast<float>(m_screenWidth),
                     ny * static_cast<float>(m_screenHeight));
}

void InputManager::set_mouse_captured(bool captured) {
    m_mouseCaptured = captured;
    SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE);
}

void InputManager::handle_pointer_down(int64_t id, glm::vec2 px) {
    ActivePointer ptr;
    ptr.pos = px;
    ptr.lastPos = px;

    if (m_touchHud.visible) {
        if (point_in_circle(px, m_touchHud.jumpButton.center, m_touchHud.jumpButton.radius * 1.15f)) {
            ptr.role = PointerRole::JumpBtn;
            m_touchHud.jumpButton.pressed = true;
            m_touchHud.jumpButton.justPressed = true;
        } else if (point_in_circle(px, m_touchHud.sprintButton.center, m_touchHud.sprintButton.radius * 1.15f)) {
            ptr.role = PointerRole::SprintBtn;
            m_touchHud.sprintButton.pressed = true;
            m_touchHud.sprintButton.justPressed = true;
        } else if (point_in_circle(px, m_touchHud.camButton.center, m_touchHud.camButton.radius * 1.15f)) {
            ptr.role = PointerRole::CamBtn;
            m_touchHud.camButton.pressed = true;
            m_touchHud.camButton.justPressed = true;
        } else if (px.x < static_cast<float>(m_screenWidth) * 0.45f && !m_touchHud.joystick.active) {
            ptr.role = PointerRole::Joystick;
            auto& joy = m_touchHud.joystick;
            joy.active = true;
            // Anchor at rest ring if touched inside it, otherwise float to touch point
            if (point_in_circle(px, joy.restCenter, joy.outerRadius * 1.2f)) {
                joy.activeCenter = joy.restCenter;
            } else {
                joy.activeCenter = px;
            }
            handle_pointer_move(id, px);
        } else {
            ptr.role = PointerRole::Look;
        }
    } else {
        ptr.role = PointerRole::Look;
    }

    m_pointers[id] = ptr;
}

void InputManager::handle_pointer_move(int64_t id, glm::vec2 px) {
    auto it = m_pointers.find(id);
    if (it == m_pointers.end()) {
        return;
    }

    ActivePointer& ptr = it->second;
    const glm::vec2 delta = px - ptr.pos;
    ptr.lastPos = ptr.pos;
    ptr.pos = px;

    if (ptr.role == PointerRole::Joystick) {
        auto& joy = m_touchHud.joystick;
        glm::vec2 offset = px - joy.activeCenter;
        const float dist = glm::length(offset);
        if (dist > joy.outerRadius && dist > 0.0001f) {
            offset = (offset / dist) * joy.outerRadius;
        }
        joy.knobPos = joy.activeCenter + offset;

        // Normalize to [-1, 1] with a small deadzone; screen up (-Y) maps to forward (+Y)
        const glm::vec2 raw = offset / std::max(joy.outerRadius, 1.0f);
        const float mag = glm::length(raw);
        constexpr float kDeadzone = 0.12f;
        if (mag < kDeadzone) {
            joy.value = glm::vec2(0.0f);
        } else {
            const float scaled = (mag - kDeadzone) / (1.0f - kDeadzone);
            const glm::vec2 dir = raw / mag;
            joy.value = glm::vec2(dir.x * scaled, -dir.y * scaled);
        }
    } else if (ptr.role == PointerRole::Look) {
        // Scale touch/drag look slightly higher than raw mouse pixels for comfortable swipe turning
        m_lookDelta += delta * 1.35f;
    }
}

void InputManager::handle_pointer_up(int64_t id) {
    auto it = m_pointers.find(id);
    if (it == m_pointers.end()) {
        return;
    }

    const PointerRole role = it->second.role;
    m_pointers.erase(it);

    switch (role) {
    case PointerRole::Joystick:
        m_touchHud.joystick.active = false;
        m_touchHud.joystick.activeCenter = m_touchHud.joystick.restCenter;
        m_touchHud.joystick.knobPos = m_touchHud.joystick.restCenter;
        m_touchHud.joystick.value = glm::vec2(0.0f);
        break;
    case PointerRole::JumpBtn:
        m_touchHud.jumpButton.pressed = false;
        break;
    case PointerRole::SprintBtn:
        m_touchHud.sprintButton.pressed = false;
        break;
    case PointerRole::CamBtn:
        m_touchHud.camButton.pressed = false;
        break;
    default:
        break;
    }
}

void InputManager::process_event(const SDL_Event& event) {
    switch (event.type) {
    case SDL_QUIT:
        m_quitRequested = true;
        break;

    case SDL_KEYDOWN:
        if (!event.key.repeat) {
            const SDL_Scancode sc = event.key.keysym.scancode;
            if (sc == SDL_SCANCODE_SPACE) {
                m_jumpKeyJustPressed = true;
            } else if (sc == SDL_SCANCODE_V) {
                m_toggleCamKeyJustPressed = true;
            } else if (sc == SDL_SCANCODE_T) {
                m_touchHud.visible = !m_touchHud.visible;
            } else if (sc == SDL_SCANCODE_R) {
                m_resetKeyJustPressed = true;
            } else if (sc == SDL_SCANCODE_TAB) {
                set_mouse_captured(!m_mouseCaptured);
            } else if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_AC_BACK) {
                if (m_mouseCaptured) {
                    set_mouse_captured(false);
                } else {
                    m_quitRequested = true;
                }
            }
        }
        break;

    case SDL_MOUSEMOTION:
        if (m_mouseCaptured) {
            m_lookDelta.x += static_cast<float>(event.motion.xrel);
            m_lookDelta.y += static_cast<float>(event.motion.yrel);
        } else if (m_pointers.find(kMousePointerId) != m_pointers.end()) {
            handle_pointer_move(kMousePointerId,
                                glm::vec2(static_cast<float>(event.motion.x),
                                          static_cast<float>(event.motion.y)));
        }
        break;

    case SDL_MOUSEBUTTONDOWN:
        if (event.button.button == SDL_BUTTON_LEFT) {
            if (!m_mouseCaptured) {
                const glm::vec2 px(static_cast<float>(event.button.x),
                                   static_cast<float>(event.button.y));
                if (m_touchHud.visible) {
                    // Let mouse interact with touch HUD controls when uncaptured
                    handle_pointer_down(kMousePointerId, px);
                } else {
                    set_mouse_captured(true);
                }
            }
        } else if (event.button.button == SDL_BUTTON_RIGHT) {
            set_mouse_captured(!m_mouseCaptured);
        }
        break;

    case SDL_MOUSEBUTTONUP:
        if (event.button.button == SDL_BUTTON_LEFT) {
            handle_pointer_up(kMousePointerId);
        }
        break;

    case SDL_FINGERDOWN: {
        // Automatically show touch HUD when real touch input is detected
        m_touchHud.visible = true;
        if (m_mouseCaptured) {
            set_mouse_captured(false);
        }
        const int64_t id = static_cast<int64_t>(event.tfinger.fingerId);
        handle_pointer_down(id, normalized_to_pixels(event.tfinger.x, event.tfinger.y));
        break;
    }

    case SDL_FINGERMOTION: {
        const int64_t id = static_cast<int64_t>(event.tfinger.fingerId);
        const glm::vec2 px = normalized_to_pixels(event.tfinger.x, event.tfinger.y);
        if (m_pointers.find(id) == m_pointers.end()) {
            handle_pointer_down(id, px);
        } else {
            handle_pointer_move(id, px);
        }
        break;
    }

    case SDL_FINGERUP: {
        const int64_t id = static_cast<int64_t>(event.tfinger.fingerId);
        handle_pointer_up(id);
        break;
    }

    default:
        break;
    }
}

glm::vec2 InputManager::move_axis() const {
    glm::vec2 axis(0.0f);
    if (m_keyState) {
        if (m_keyState[SDL_SCANCODE_D] || m_keyState[SDL_SCANCODE_RIGHT]) axis.x += 1.0f;
        if (m_keyState[SDL_SCANCODE_A] || m_keyState[SDL_SCANCODE_LEFT]) axis.x -= 1.0f;
        if (m_keyState[SDL_SCANCODE_W] || m_keyState[SDL_SCANCODE_UP]) axis.y += 1.0f;
        if (m_keyState[SDL_SCANCODE_S] || m_keyState[SDL_SCANCODE_DOWN]) axis.y -= 1.0f;
    }

    axis += m_touchHud.joystick.value;

    const float len = glm::length(axis);
    if (len > 1.0f) {
        axis /= len;
    }
    return axis;
}

bool InputManager::jump_pressed() const {
    return m_jumpKeyJustPressed || m_touchHud.jumpButton.justPressed;
}

bool InputManager::jump_held() const {
    const bool keyHeld = m_keyState && m_keyState[SDL_SCANCODE_SPACE];
    return keyHeld || m_touchHud.jumpButton.pressed;
}

bool InputManager::sprint_held() const {
    const bool keyHeld = m_keyState && (m_keyState[SDL_SCANCODE_LSHIFT] || m_keyState[SDL_SCANCODE_RSHIFT]);
    return keyHeld || m_touchHud.sprintButton.pressed;
}

bool InputManager::toggle_camera_pressed() const {
    return m_toggleCamKeyJustPressed || m_touchHud.camButton.justPressed;
}

bool InputManager::reset_player_pressed() const {
    return m_resetKeyJustPressed;
}
