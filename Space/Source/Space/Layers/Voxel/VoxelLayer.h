#pragma once
#include "Space/Core/Layer.h"

#include "Space/Rendering/Shader.h"
#include "Space/Rendering/Texture.h"
#include "Space/Rendering/VertexArray.h"

#include "Space/Events/ApplicationEvent.h"

namespace Space
{
    class VoxelLayer : public Layer
    {
    public:
        VoxelLayer();
        ~VoxelLayer() = default;

        virtual void OnAttach() override;
        virtual void OnDetach() override;
        virtual void OnUpdate() override;
        virtual void OnEvent(Event& event) override;
    private:
        bool OnWindowResize(WindowResizeEvent& e);
    private:
        std::shared_ptr<Texture> m_GameTex;
        glm::vec2 m_ScreenSize;

        std::shared_ptr<Shader> m_RaycastShader;
        std::shared_ptr<Shader> m_ScreenQuadShader;

        std::shared_ptr<VertexArray> m_ScreenVA;

        unsigned int m_OctreeSSBO;

        float m_Time = 0;
    };
}
