#pragma once

#include <chrono>
#include <cstdint>

namespace Space
{
    class Time
    {
        using Clock = std::chrono::steady_clock;
    public:
        static void Update()
        {
            auto currentTime = Clock::now();

            std::chrono::duration<float> elapsed = currentTime - m_LastFrameTime;
            m_DeltaTime = elapsed.count();
            m_LastFrameTime = currentTime;

            m_FPSTimer += m_DeltaTime;
            m_Frames++;

            if (m_FPSTimer >= 1.0f)
            {
                float currentFPS = static_cast<float>(m_Frames) / m_FPSTimer;
                m_FPS = (m_FPS == 0.0f) ? currentFPS : (currentFPS * 0.5f + m_FPS * 0.5f);
                m_FrameTime = 1000.0 / (m_FPS == 0.0f ? 0.001 : m_FPS);
                
                m_Frames = 0;
                m_FPSTimer = 0.0f;
            }
        }

        static float GetDeltaTime() { return m_DeltaTime; }
        static float GetFPS() { return m_FPS; }
        static float GetFrameTime() { return m_FrameTime; }
    private:
        static inline Clock::time_point m_LastFrameTime = Clock::now();
        static inline uint32_t m_Frames = 0;
        static inline double m_FrameTime = 0.0;
        static inline float m_DeltaTime = 0.0f;
        static inline float m_FPSTimer = 0.0f;
        static inline float m_FPS = 0.0f;
    };
}
