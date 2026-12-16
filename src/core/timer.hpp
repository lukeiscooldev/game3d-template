#pragma once

#include <SDL.h>
#include <algorithm>

/// High-resolution frame timer with fixed-timestep accumulator support.
class FrameTimer {
public:
    explicit FrameTimer(float fixedStep = 1.0f / 60.0f)
        : m_fixedStep(fixedStep)
        , m_lastTicks(SDL_GetPerformanceCounter())
        , m_freq(static_cast<double>(SDL_GetPerformanceFrequency())) {}

    /// Advances the timer and returns clamped frame delta time in seconds.
    float tick() {
        const uint64_t now = SDL_GetPerformanceCounter();
        const double rawDt = static_cast<double>(now - m_lastTicks) / m_freq;
        m_lastTicks = now;

        // Clamp dt to avoid spiral-of-death after window drag or breakpoint
        const float dt = std::min(static_cast<float>(rawDt), 0.1f);
        m_accumulator += dt;
        m_elapsed += dt;

        m_fpsTimer += dt;
        ++m_frameCount;
        if (m_fpsTimer >= 0.5f) {
            m_fps = static_cast<float>(m_frameCount) / m_fpsTimer;
            m_fpsTimer = 0.0f;
            m_frameCount = 0;
        }
        return dt;
    }

    bool consume_fixed_step() {
        if (m_accumulator >= m_fixedStep) {
            m_accumulator -= m_fixedStep;
            return true;
        }
        return false;
    }

    float fixed_step() const { return m_fixedStep; }
    float alpha() const { return m_accumulator / m_fixedStep; }
    float elapsed() const { return m_elapsed; }
    float fps() const { return m_fps; }

private:
    float m_fixedStep = 1.0f / 60.0f;
    float m_accumulator = 0.0f;
    float m_elapsed = 0.0f;
    float m_fpsTimer = 0.0f;
    float m_fps = 0.0f;
    int m_frameCount = 0;
    uint64_t m_lastTicks = 0;
    double m_freq = 1.0;
};
