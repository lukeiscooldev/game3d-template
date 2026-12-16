#include "core/input.hpp"

#include <algorithm>
#include <cmath>
#include <glm/geometric.hpp>

namespace {

bool point_in_circle(const glm::vec2& p, const glm::vec2& center, float radius) {
    const glm::vec2 d = p - center;
    return glm::dot(d, d) <= radius * radius;
}

bool point_in_rect(const glm::vec2& p, const glm::vec2& rMin, const glm::vec2& rMax) {
    return p.x >= rMin.x && p.x <= rMax.x && p.y >= rMin.y && p.y <= rMax.y;
}

} // namespace

void InputManager::update_layout(int screenWidth, int screenHeight) {
    m_screenWidth = std::max(1, screenWidth);
    m_screenHeight = std::max(1, screenHeight);

    const float minDim = static_cast<float>(std::min(m_screenWidth, m_screenHeight));
    const float scale = std::clamp(minDim / 720.0f, 0.70f, 1.45f);

    auto& joy = m_touchHud.joystick;
    joy.outerRadius = 72.0f * scale;
    joy.knobRadius = 27.0f * scale;
    const float margin = 42.0f * scale;
    joy.restCenter = glm::vec2(margin + joy.outerRadius,
                               static_cast<float>(m_screenHeight) - margin - joy.outerRadius);
    if (!joy.active) {
        joy.activeCenter = joy.restCenter;
        joy.knobPos = joy.restCenter;
        joy.value = glm::vec2(0.0f);
    }

    const float w = static_cast<float>(m_screenWidth);
    const float h = static_cast<float>(m_screenHeight);

    // Top-left Menu button next to GTA Radar
    m_touchHud.menuBtnMin = {166.0f, 18.0f};
    m_touchHud.menuBtnMax = {246.0f, 52.0f};

    // Top-right GTA Weapon Card
    m_touchHud.weaponCardMin = {w - 230.0f, 16.0f};
    m_touchHud.weaponCardMax = {w - 16.0f, 82.0f};

    // Bottom-right Touch Action cluster
    auto& fire = m_touchHud.fireButton;
    fire.radius = 46.0f * scale;
    fire.center = {w - margin - fire.radius, h - margin - fire.radius};

    auto& jump = m_touchHud.jumpButton;
    jump.radius = 36.0f * scale;
    jump.center = {fire.center.x - fire.radius - jump.radius - 18.0f * scale,
                   fire.center.y + 8.0f * scale};

    auto& reload = m_touchHud.reloadButton;
    reload.radius = 30.0f * scale;
    reload.center = {jump.center.x - jump.radius - reload.radius - 16.0f * scale,
                     jump.center.y + 12.0f * scale};

    auto& sprint = m_touchHud.sprintButton;
    sprint.radius = 30.0f * scale;
    sprint.center = {jump.center.x - 10.0f * scale,
                     jump.center.y - jump.radius - sprint.radius - 18.0f * scale};

    auto& cam = m_touchHud.camButton;
    cam.radius = 30.0f * scale;
    cam.center = {fire.center.x + 6.0f * scale,
                  fire.center.y - fire.radius - cam.radius - 20.0f * scale};

    auto& wheel = m_touchHud.wheelButton;
    wheel.radius = 30.0f * scale;
    wheel.center = {cam.center.x - cam.radius - wheel.radius - 16.0f * scale,
                    cam.center.y - 6.0f * scale};
}

void InputManager::clear_active_pointers() {
    m_pointers.clear();
    m_mouseFireHeld = false;
    m_touchHud.joystick.active = false;
    m_touchHud.joystick.value = {0.0f, 0.0f};
    m_touchHud.fireButton.pressed = false;
    m_touchHud.jumpButton.pressed = false;
    m_touchHud.reloadButton.pressed = false;
    m_touchHud.sprintButton.pressed = false;
    m_touchHud.camButton.pressed = false;
    m_touchHud.wheelButton.pressed = false;
}

void InputManager::begin_frame(int screenWidth, int screenHeight, bool uiMode) {
    m_keyState = SDL_GetKeyboardState(nullptr);
    m_lookDelta = glm::vec2(0.0f);
    m_jumpKeyJustPressed = false;
    m_reloadKeyJustPressed = false;
    m_toggleCamKeyJustPressed = false;
    m_pauseKeyJustPressed = false;
    m_mouseFireJustPressed = false;
    m_selectedWeaponSlot = -1;
    m_weaponCycleDelta = 0;

    m_uiTapPressed = false;
    m_uiUpPressed = false;
    m_uiDownPressed = false;
    m_uiActivatePressed = false;
    m_menuButtonJustPressed = false;

    m_touchHud.fireButton.justPressed = false;
    m_touchHud.jumpButton.justPressed = false;
    m_touchHud.reloadButton.justPressed = false;
    m_touchHud.sprintButton.justPressed = false;
    m_touchHud.camButton.justPressed = false;
    m_touchHud.wheelButton.justPressed = false;

    if (uiMode) {
        int mx = 0, my = 0;
        SDL_GetMouseState(&mx, &my);
        m_uiPointerPos = {static_cast<float>(mx), static_cast<float>(my)};
    }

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

    // Top-left MENU button & Top-right Weapon Card always work when visible
    if (point_in_rect(px, m_touchHud.menuBtnMin, m_touchHud.menuBtnMax)) {
        m_menuButtonJustPressed = true;
        return;
    }
    if (point_in_rect(px, m_touchHud.weaponCardMin, m_touchHud.weaponCardMax)) {
        m_weaponCycleDelta += 1;
        return;
    }

    if (m_touchHud.visible) {
        if (point_in_circle(px, m_touchHud.fireButton.center, m_touchHud.fireButton.radius * 1.15f)) {
            ptr.role = PointerRole::FireBtn;
            m_touchHud.fireButton.pressed = true;
            m_touchHud.fireButton.justPressed = true;
        } else if (point_in_circle(px, m_touchHud.jumpButton.center, m_touchHud.jumpButton.radius * 1.15f)) {
            ptr.role = PointerRole::JumpBtn;
            m_touchHud.jumpButton.pressed = true;
            m_touchHud.jumpButton.justPressed = true;
        } else if (point_in_circle(px, m_touchHud.reloadButton.center, m_touchHud.reloadButton.radius * 1.15f)) {
            ptr.role = PointerRole::ReloadBtn;
            m_touchHud.reloadButton.pressed = true;
            m_touchHud.reloadButton.justPressed = true;
        } else if (point_in_circle(px, m_touchHud.sprintButton.center, m_touchHud.sprintButton.radius * 1.15f)) {
            ptr.role = PointerRole::SprintBtn;
            m_touchHud.sprintButton.pressed = true;
            m_touchHud.sprintButton.justPressed = true;
        } else if (point_in_circle(px, m_touchHud.camButton.center, m_touchHud.camButton.radius * 1.15f)) {
            ptr.role = PointerRole::CamBtn;
            m_touchHud.camButton.pressed = true;
            m_touchHud.camButton.justPressed = true;
        } else if (point_in_circle(px, m_touchHud.wheelButton.center, m_touchHud.wheelButton.radius * 1.15f)) {
            ptr.role = PointerRole::WheelBtn;
            m_touchHud.wheelButton.pressed = true;
            m_touchHud.wheelButton.justPressed = true;
            m_wheelCursor = {0.0f, -110.0f};
        } else if (px.x < static_cast<float>(m_screenWidth) * 0.44f && !m_touchHud.joystick.active) {
            ptr.role = PointerRole::Joystick;
            auto& joy = m_touchHud.joystick;
            joy.active = true;
            if (point_in_circle(px, joy.restCenter, joy.outerRadius * 1.2f)) {
                joy.activeCenter = joy.restCenter;
            } else {
                joy.activeCenter = px;
            }
            m_pointers[id] = ptr;
            handle_pointer_move(id, px);
            return;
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
    if (it == m_pointers.end()) return;

    ActivePointer& ptr = it->second;
    const glm::vec2 delta = px - ptr.pos;
    ptr.pos = px;

    if (ptr.role == PointerRole::Joystick) {
        auto& joy = m_touchHud.joystick;
        glm::vec2 offset = px - joy.activeCenter;
        const float dist = glm::length(offset);
        if (dist > joy.outerRadius && dist > 0.0001f) {
            offset = (offset / dist) * joy.outerRadius;
        }
        joy.knobPos = joy.activeCenter + offset;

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
    } else if (ptr.role == PointerRole::WheelBtn) {
        m_wheelCursor += delta * 2.2f;
        const float d = glm::length(m_wheelCursor);
        if (d > 140.0f) m_wheelCursor = (m_wheelCursor / d) * 140.0f;
    } else if (ptr.role == PointerRole::Look) {
        m_lookDelta += delta * 1.35f;
    }
}

void InputManager::handle_pointer_up(int64_t id) {
    auto it = m_pointers.find(id);
    if (it == m_pointers.end()) return;

    const PointerRole role = it->second.role;
    m_pointers.erase(it);

    switch (role) {
    case PointerRole::Joystick:
        m_touchHud.joystick.active = false;
        m_touchHud.joystick.activeCenter = m_touchHud.joystick.restCenter;
        m_touchHud.joystick.knobPos = m_touchHud.joystick.restCenter;
        m_touchHud.joystick.value = glm::vec2(0.0f);
        break;
    case PointerRole::FireBtn:
        m_touchHud.fireButton.pressed = false;
        break;
    case PointerRole::JumpBtn:
        m_touchHud.jumpButton.pressed = false;
        break;
    case PointerRole::ReloadBtn:
        m_touchHud.reloadButton.pressed = false;
        break;
    case PointerRole::SprintBtn:
        m_touchHud.sprintButton.pressed = false;
        break;
    case PointerRole::CamBtn:
        m_touchHud.camButton.pressed = false;
        break;
    case PointerRole::WheelBtn:
        m_touchHud.wheelButton.pressed = false;
        break;
    default:
        break;
    }
}

void InputManager::process_event(const SDL_Event& event, bool uiMode) {
    switch (event.type) {
    case SDL_QUIT:
        m_quitRequested = true;
        break;

    case SDL_KEYDOWN:
        if (!event.key.repeat) {
            const SDL_Scancode sc = event.key.keysym.scancode;
            if (uiMode) {
                if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W) m_uiUpPressed = true;
                else if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S) m_uiDownPressed = true;
                else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_SPACE) m_uiActivatePressed = true;
                else if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_AC_BACK || sc == SDL_SCANCODE_P) {
                    m_pauseKeyJustPressed = true;
                }
            } else {
                if (sc == SDL_SCANCODE_SPACE) m_jumpKeyJustPressed = true;
                else if (sc == SDL_SCANCODE_R) m_reloadKeyJustPressed = true;
                else if (sc == SDL_SCANCODE_V) m_toggleCamKeyJustPressed = true;
                else if (sc == SDL_SCANCODE_E) m_weaponCycleDelta += 1;
                else if (sc == SDL_SCANCODE_T) m_touchHud.visible = !m_touchHud.visible;
                else if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_6) {
                    m_selectedWeaponSlot = static_cast<int>(sc - SDL_SCANCODE_1);
                } else if (sc == SDL_SCANCODE_TAB) {
                    set_mouse_captured(!m_mouseCaptured);
                } else if (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_AC_BACK || sc == SDL_SCANCODE_P) {
                    m_pauseKeyJustPressed = true;
                }
            }
        }
        break;

    case SDL_MOUSEWHEEL:
        if (!uiMode && event.wheel.y != 0) {
            m_weaponCycleDelta += (event.wheel.y > 0) ? -1 : 1;
        }
        break;

    case SDL_MOUSEMOTION:
        if (uiMode) {
            m_uiPointerPos = {static_cast<float>(event.motion.x), static_cast<float>(event.motion.y)};
        } else if (weapon_wheel_held()) {
            m_wheelCursor.x += static_cast<float>(event.motion.xrel) * 1.4f;
            m_wheelCursor.y += static_cast<float>(event.motion.yrel) * 1.4f;
            const float d = glm::length(m_wheelCursor);
            if (d > 140.0f) m_wheelCursor = (m_wheelCursor / d) * 140.0f;
        } else if (m_mouseCaptured) {
            m_lookDelta.x += static_cast<float>(event.motion.xrel);
            m_lookDelta.y += static_cast<float>(event.motion.yrel);
        } else if (m_pointers.find(kMousePointerId) != m_pointers.end()) {
            handle_pointer_move(kMousePointerId,
                                {static_cast<float>(event.motion.x), static_cast<float>(event.motion.y)});
        }
        break;

    case SDL_MOUSEBUTTONDOWN:
        if (uiMode) {
            if (event.button.button == SDL_BUTTON_LEFT) {
                m_uiPointerPos = {static_cast<float>(event.button.x), static_cast<float>(event.button.y)};
                m_uiTapPressed = true;
            }
        } else if (event.button.button == SDL_BUTTON_LEFT) {
            if (m_mouseCaptured) {
                m_mouseFireHeld = true;
                m_mouseFireJustPressed = true;
            } else if (m_touchHud.visible) {
                handle_pointer_down(kMousePointerId,
                                    {static_cast<float>(event.button.x), static_cast<float>(event.button.y)});
            } else {
                set_mouse_captured(true);
            }
        } else if (event.button.button == SDL_BUTTON_RIGHT) {
            set_mouse_captured(!m_mouseCaptured);
        }
        break;

    case SDL_MOUSEBUTTONUP:
        if (event.button.button == SDL_BUTTON_LEFT) {
            m_mouseFireHeld = false;
            handle_pointer_up(kMousePointerId);
        }
        break;

    case SDL_FINGERDOWN: {
        m_touchHud.visible = true;
        if (m_mouseCaptured) {
            set_mouse_captured(false);
        }
        const glm::vec2 px = normalized_to_pixels(event.tfinger.x, event.tfinger.y);
        if (uiMode) {
            m_uiPointerPos = px;
            m_uiTapPressed = true;
        } else {
            handle_pointer_down(static_cast<int64_t>(event.tfinger.fingerId), px);
        }
        break;
    }

    case SDL_FINGERMOTION:
        if (!uiMode) {
            const int64_t id = static_cast<int64_t>(event.tfinger.fingerId);
            const glm::vec2 px = normalized_to_pixels(event.tfinger.x, event.tfinger.y);
            if (m_pointers.find(id) == m_pointers.end()) {
                handle_pointer_down(id, px);
            } else {
                handle_pointer_move(id, px);
            }
        }
        break;

    case SDL_FINGERUP:
        if (!uiMode) {
            handle_pointer_up(static_cast<int64_t>(event.tfinger.fingerId));
        }
        break;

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
    if (len > 1.0f) axis /= len;
    return axis;
}

bool InputManager::jump_pressed() const {
    return m_jumpKeyJustPressed || m_touchHud.jumpButton.justPressed;
}

bool InputManager::sprint_held() const {
    const bool keyHeld = m_keyState && (m_keyState[SDL_SCANCODE_LSHIFT] || m_keyState[SDL_SCANCODE_RSHIFT]);
    return keyHeld || m_touchHud.sprintButton.pressed;
}

bool InputManager::fire_pressed() const {
    return m_mouseFireJustPressed || m_touchHud.fireButton.justPressed;
}

bool InputManager::fire_held() const {
    return m_mouseFireHeld || m_touchHud.fireButton.pressed;
}

bool InputManager::reload_pressed() const {
    return m_reloadKeyJustPressed || m_touchHud.reloadButton.justPressed;
}

bool InputManager::toggle_camera_pressed() const {
    return m_toggleCamKeyJustPressed || m_touchHud.camButton.justPressed;
}

bool InputManager::pause_pressed() const {
    return m_pauseKeyJustPressed || m_menuButtonJustPressed;
}

bool InputManager::weapon_wheel_held() const {
    const bool keyHeld = m_keyState && m_keyState[SDL_SCANCODE_Q];
    return keyHeld || m_touchHud.wheelButton.pressed;
}
