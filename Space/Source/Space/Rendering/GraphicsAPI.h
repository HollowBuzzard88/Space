#pragma once

#include "Space/Rendering/VertexArray.h"

namespace Space
{
    class GraphicsAPI
    {
    public:
        virtual ~GraphicsAPI() = default;

        virtual void Init() = 0;

        virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;

        virtual void SetClearColor(const glm::vec4& color) = 0;
        virtual void Clear() = 0;

        virtual void SetMask(float left, float bottom, float width, float height) = 0;
        virtual void DisableMask() = 0;

        virtual bool IsMasking() const = 0;

        virtual void DrawIndexed(VertexArray* vertexArray) = 0;

        static GraphicsAPI* Create();
    };
}
