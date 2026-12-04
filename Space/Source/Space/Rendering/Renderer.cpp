#include "SP_pch.h"
#include "Space/Rendering/Renderer.h"

#include "Space/Core/Application.h"
#include "Space/Core/AssetManager.h"

#include "Space/UI/Color.h"

namespace Space
{
    void Renderer::Init()
    {
        Window& w = Application::Get().GetWindow();
        m_ViewportSize = glm::vec2(w.GetWidth(), w.GetHeight());

        m_GraphicsAPI = GraphicsAPI::Create();
        m_GraphicsAPI->Init();

        m_TextRenderer = std::make_shared<TextRenderer>();

        if (!m_TextRenderer->Init(AssetManager::GetAbsolutePath("Fonts/consola.ttf"), 18.0f))
            m_TextRenderer->Init("C:/Windows/Fonts/Consolas.ttf", 18.0f);
    }

    void Renderer::BeginScene(const glm::mat4& viewProjectionMatrix)
    {
        if (begunScene)
        {
            SP_CORE_WARN("Can't begin a scene before the last one is finished.");
            return;
        }

        m_ViewProjectionMatrix = viewProjectionMatrix;
        m_DrawQueue.clear();
        
        m_GraphicsAPI->SetClearColor({0.92f, 0.25f, 0.2f, 1.0f});
        m_GraphicsAPI->Clear();

        begunScene = true;
    }

    void Renderer::Submit(const Layer* layer, const std::shared_ptr<Shader>& shader, const std::shared_ptr<VertexArray>& vertexArray, const glm::mat4& transform, const glm::vec4& color)
    {
        if (!begunScene)
        {
            SP_CORE_ERROR("Unable to submit render call before 'BeginScene()' has been called.");
            return;
        }

        RenderCommand cmd;
        cmd.shader = shader.get();
        //cmd.material = material;
        cmd.vertexArray = vertexArray.get();
        cmd.transform = transform;
        cmd.color = color;

        m_DrawQueue[layer].push_back(cmd);
    }

    void Renderer::SubmitText(const Layer *layer, const std::string &text, glm::vec2 baselinePos, const glm::vec4 &color, glm::ivec4 mask)
    {
        if (!m_TextRenderer->IsReady())
        {
            SP_CORE_ERROR("Textrenderer failed to initiaize.");
            return;
        }

        if (!begunScene)
        {
            SP_CORE_ERROR("Unable to submit render call before 'BeginScene()' has been called.");
            return;
        }

        TextRenderCommand cmd;
        cmd.text = text;
        cmd.baselinePos = baselinePos;
        cmd.color = color;
        cmd.scissor = mask;

        m_DrawQueue[layer].push_back(cmd);
    }

    void Renderer::EndScene(LayerStack& layerStack)
    {
        if (!begunScene)
        {
            SP_CORE_ERROR("Unable to 'EndScene()' before 'BeginScene()' has been called.");
            return;
        }

        SortQueue(layerStack);
        Flush();

        begunScene = false;
    }

    void Renderer::SortQueue(LayerStack& layerStack)
    {
        // Sort the draw queue to have it in the order it should be rendered
        std::map<const Layer*, std::vector<std::variant<TextRenderCommand, RenderCommand>>> orderedQueue;

        for (Layer* layer : layerStack)
        {
            orderedQueue[layer] = m_DrawQueue[layer];
        }

        m_DrawQueue = orderedQueue;
    }

    void Renderer::Flush()
    {
        Shader* lastShader = nullptr;

        for (const std::pair<const Layer*, std::vector<std::variant<TextRenderCommand, RenderCommand>>>& element : m_DrawQueue)
        {
            const std::vector<std::variant<TextRenderCommand, RenderCommand>> renderCalls = element.second;

            for (const auto& cmd : renderCalls)
            {
                if (std::holds_alternative<RenderCommand>(cmd))
                {
                    const RenderCommand& render = std::get<RenderCommand>(cmd);

                    // Only bind the shader if it changed from the previous command
                    if (render.shader != lastShader)
                    {
                        render.shader->Bind();
                        render.shader->SetMat4("uViewProj", m_ViewProjectionMatrix);
                        lastShader = render.shader;
                    }

                    //cmd.material->Bind();
                    render.shader->SetMat4("uTransform", render.transform);
                    render.shader->SetVec4("uCol", render.color);

                    render.vertexArray->Bind();
                    m_GraphicsAPI->DrawIndexed(render.vertexArray);
                }
                else if (std::holds_alternative<TextRenderCommand>(cmd))
                {
                    const TextRenderCommand& text = std::get<TextRenderCommand>(cmd);

                    if (text.scissor.z > 0)
                    {
                        m_GraphicsAPI->SetMask(text.scissor.x, text.scissor.y, text.scissor.z, text.scissor.w);
                    }

                    m_TextRenderer->Draw(text.text, text.baselinePos, text.color, m_ViewportSize);

                    m_GraphicsAPI->DisableMask();
                }
                else
                    SP_CORE_ERROR("Invalid command send to render.");
            }
        }

        m_DrawQueue.clear();
    }

    void Renderer::OnWindowResize(uint32_t width, uint32_t height)
    {
        if (width == 0 || height == 0) return;

        m_GraphicsAPI->SetViewport(0, 0, width, height);
        m_ViewportSize = glm::vec2(width, height);
    }

    void Renderer::Shutdown()
    {
    }
}
