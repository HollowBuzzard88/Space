#pragma once

#include "Space/Rendering/Shader.h"
#include "Space/Rendering/VertexArray.h"
#include "Space/Rendering/RenderCommand.h"
#include "Space/Rendering/GraphicsAPI.h"

#include "Space/Core/Layer.h"
#include "Space/Core/LayerStack.h"

#include "Space/Rendering/UI/TextRenderer.h"

#include <map>
#include <variant>

namespace Space
{
    class Color;

    class Renderer
    {
    public:
        Renderer() = default;

        void Init();
        void Shutdown();

        void OnWindowResize(uint32_t width, uint32_t height);


        void BeginScene(const glm::mat4& viewProjectionMatrix);

        void Submit(const Layer* layer, const std::shared_ptr<Shader>& shader, const std::shared_ptr<VertexArray>& vertexArray,
                    const glm::mat4& transform, const glm::vec4& color);
        void SubmitText(const Layer* layer, const std::string& text, glm::vec2 baselinePos, const glm::vec4& color, glm::ivec4 mask = glm::ivec4(0.0f));

        void EndScene(LayerStack& layerStack);

        std::shared_ptr<TextRenderer> GetTextRenderer() const { return m_TextRenderer; }
    private:
        void SortQueue(LayerStack& layerStack);
        void Flush();
    private:
        GraphicsAPI* m_GraphicsAPI = nullptr;
        std::shared_ptr<TextRenderer> m_TextRenderer;

        std::map<const Layer*, std::vector<std::variant<TextRenderCommand, RenderCommand>>> m_DrawQueue;

        glm::mat4 m_ViewProjectionMatrix;
        glm::vec2 m_ViewportSize;

        bool begunScene = false;
    };
}
