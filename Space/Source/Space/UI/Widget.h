#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Space/Rendering/VertexArray.h"
#include "Space/Rendering/Shader.h"

#include "Space/UI/Color.h"

#include "Space/Core/Layer.h"
#include "Space/Core/AssetManager.h"

namespace Space
{
    class Renderer;

    class Widget
    {
    public:
        explicit Widget(const glm::vec2& position, const glm::vec2& size, const Color color)
            : m_Position(position), m_Size(size), m_Color(color)
        {
            UpdateTransform();
        }

        virtual ~Widget() = default;

        void SetPosition(const glm::vec2& p) { m_Position = p; UpdateTransform(); }
        void SetSize(const glm::vec2& s) { m_Size = s; UpdateTransform(); }
        void SetColor(const Color& c) { m_Color = c; }

        // Called before the widget is rendered
        virtual void EarlyUpdate(const Layer* layer, std::shared_ptr<Renderer> renderer) = 0;

        // Called after the widget is rendered allowing for additions to the widget above the main body
        virtual void LateUpdate(const Layer* layer, std::shared_ptr<Renderer> renderer) = 0;
    public:
        glm::vec2 GetPosition() const { return m_Position; }
        glm::vec2 GetSize() const { return m_Size; }
        Color GetColor() const { return m_Color; }

        std::shared_ptr<VertexArray> GetVertexArray() const { return m_VA; }
        std::shared_ptr<Shader> GetShader() const { return m_Shader; }

        glm::mat4 GetTransform() const { return m_Transform; }
    protected:
        void Init()
        {
            if (!initialized)
            {
                s_QuadVA = VertexArray::Create();
                float vertices[4 * 2] =
                {
                -0.5f, -0.5f,
                    0.5f, -0.5f,
                    0.5f,  0.5f,
                -0.5f,  0.5f
                };
                uint32_t indices[6] = { 0, 1, 2, 2, 3, 0 };

                std::shared_ptr<VertexBuffer> VB = VertexBuffer::Create(vertices, sizeof(vertices));
                VB->SetLayout({
                    { ShaderDataType::Float2, "inPos" }
                });
                s_QuadVA->AddVertexBuffer(VB);

                std::shared_ptr<IndexBuffer> IB = IndexBuffer::Create(indices, sizeof(indices) / sizeof(uint32_t));
                s_QuadVA->SetIndexBuffer(IB);

                s_QuadShader = Shader::Create(Space::AssetManager::GetAbsolutePath("Shaders/UIFlatColor.glsl"));

                initialized = true;
            }
        }

        glm::mat4 QuadTransform(glm::vec2 position, glm::vec2 size) const
        { 
            return glm::translate(glm::mat4(1.0f), glm::vec3(position + size * 0.5f, 0.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(size, 1.0f));
        }

        void UpdateTransform()
        {
            m_Transform = glm::translate(glm::mat4(1.0f), glm::vec3(m_Position + m_Size * 0.5f, 0.0f)) * glm::scale(glm::mat4(1.0f), glm::vec3(m_Size, 1.0f));
        }
    protected:
        glm::vec2 m_Position, m_Size;
        Color m_Color;

        std::shared_ptr<VertexArray> m_VA;
        std::shared_ptr<Shader> m_Shader;

        static std::shared_ptr<Shader> s_QuadShader;
        static std::shared_ptr<VertexArray> s_QuadVA;

        glm::mat4 m_Transform;
    private:
        bool initialized = false;
    };
}
