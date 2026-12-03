#pragma once
#include "Space/UI/Widgets.h"

namespace Space
{
    class Panel : public Widget
    {
    public:
        Panel(const glm::vec2& position, const glm::vec2& size, const Color& color)
            : Widget(position, size, color)
        {
            Init();

            m_VA = s_QuadVA;
            m_Shader = s_QuadShader;
        }

        virtual void EarlyUpdate(const Layer* layer, std::shared_ptr<Renderer> renderer) override
        {
            m_Transform = glm::translate(glm::mat4(1.0f), glm::vec3(m_Position + m_Size * 0.5f, 0.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(m_Size, 1.0f));
        }

        virtual void LateUpdate(const Layer* layer, std::shared_ptr<Renderer> renderer) override
        {
        }
    };
}
