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
        }

        virtual void LateUpdate(const Layer* layer, std::shared_ptr<Renderer> renderer) override
        {
        }
    };
}
