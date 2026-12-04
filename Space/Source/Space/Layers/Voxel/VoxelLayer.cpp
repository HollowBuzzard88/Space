#include "SP_pch.h"
#include "Space/Layers/Voxel/VoxelLayer.h"

#include "Space/Core/AssetManager.h"
#include "Space/Core/Application.h"
#include "Space/Core/Window.h"
#include "Space/Core/Time.h"

#include <glad/glad.h>

namespace Space
{
    VoxelLayer::VoxelLayer()
        : Layer("Voxel Layer")
    {
    }

    struct OctreeNode {
        uint32_t firstChildIndex = 0;
        uint32_t voxelData = 0;
    };

    std::vector<OctreeNode> nodes;

    void buildFloorOctree(std::vector<OctreeNode>& nodes, int depth) {
        nodes.clear();
        nodes.emplace_back(); // Index 0 = Root node

        // Pre-allocate exact memory to avoid vector reallocations (1 + 8 + 32 + 128 + ...)
        size_t totalNodes = 1;
        for (int d = 0; d < depth; ++d) {
            totalNodes += 8ULL * (1ULL << (2 * d));
        }
        nodes.reserve(totalNodes);

        // Recursive lambda: only subdivides children touching the bottom layer (y == 0)
        auto build = [&](auto& self, uint32_t nodeIdx, int x, int z, int currentDepth) -> void {
            if (currentDepth == depth) {
                // Checkerboard pattern for easy visual depth perception
                bool even = ((x + z) & 1) == 0;
                nodes[nodeIdx].voxelData = even ? 0xFF4080FFu : 0xFFD0D0D0u;
                return;
            }

            uint32_t firstChild = static_cast<uint32_t>(nodes.size());
            nodes.resize(firstChild + 8);
            nodes[nodeIdx].firstChildIndex = firstChild;

            // Child index formula: (ox << 2) | (oy << 1) | oz
            // For oy == 1 (upper half), nodes remain default-initialized (firstChildIndex = 0, voxelData = 0 = air)
            for (int ox = 0; ox < 2; ++ox) {
                for (int oz = 0; oz < 2; ++oz) {
                    uint32_t offset = (ox << 2) | (0 << 1) | oz; // oy = 0
                    self(self, firstChild + offset, (x << 1) | ox, (z << 1) | oz, currentDepth + 1);
                }
            }
        };

        build(build, 0, 0, 0, 0);
    }

    void VoxelLayer::OnAttach()
    {
        Window& w = Application::Get().GetWindow();
        m_ScreenSize = glm::vec2(w.GetWidth(), w.GetHeight());

        TextureSpecification specs;
        specs.Width = m_ScreenSize.x;
        specs.Height = m_ScreenSize.y;
        specs.Format = ImageFormat::RGBA32F;

        m_GameTex = Texture2D::Create(specs);
        glBindImageTexture(0, m_GameTex->GetRendererID(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

        m_ScreenVA= VertexArray::Create();
        float vertices[4 * 5] =
        {
           -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
            1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
            1.0f,  1.0f, 0.0f, 1.0f, 1.0f,
           -1.0f,  1.0f, 0.0f, 0.0f, 1.0f
        };
        uint32_t indices[6] = { 0, 1, 2, 2, 3, 0 };
        std::shared_ptr<VertexBuffer> VB = VertexBuffer::Create(vertices, sizeof(vertices));
        VB->SetLayout({ { ShaderDataType::Float3, "inPos"},
                        { ShaderDataType::Float2, "inUV"} });
        m_ScreenVA->AddVertexBuffer(VB);

        std::shared_ptr<IndexBuffer> IB = IndexBuffer::Create(indices, sizeof(indices) / sizeof(uint32_t));
        m_ScreenVA->SetIndexBuffer(IB);

        m_RaycastShader = Shader::Create(AssetManager::GetAbsolutePath("Shaders/Traversal.glsl"));
        m_ScreenQuadShader = Shader::Create(AssetManager::GetAbsolutePath("Shaders/ScreenTexture.glsl"));

        buildFloorOctree(nodes, 6);

        glGenBuffers(1, &m_OctreeSSBO);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_OctreeSSBO);
        glBufferData(GL_SHADER_STORAGE_BUFFER, nodes.size() * sizeof(OctreeNode),
                    nodes.data(),
                    GL_STATIC_DRAW);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_OctreeSSBO);
    }

    void VoxelLayer::OnUpdate()
    {
        Window& w = Application::Get().GetWindow();

        float aspect = (float)w.GetWidth() / (float)w.GetHeight();
        glm::vec3 camPos(16.0f, 12.0f, 50.0f);
        glm::mat4 camProj = glm::perspective(glm::radians(60.0f), aspect, 0.1f, 500.0f);
        glm::mat4 camView = glm::lookAt(camPos, glm::vec3(16.0f, 0.0f, 16.0f), glm::vec3(0, 1, 0));

        glm::vec3 c(16.0f, 0.0f, 16.0f); // pivot in local space
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f))
                        * glm::translate(glm::mat4(1.0f), c)
                        * glm::rotate(glm::mat4(1.0f), m_Time, glm::vec3(0, 1, 0))
                        * glm::translate(glm::mat4(1.0f), -c);

        m_RaycastShader->Bind();
        m_RaycastShader->SetFloat("worldSize", 32.0f);
        m_RaycastShader->SetVec3("cameraPos", camPos);
        m_RaycastShader->SetMat4("invProjection", glm::inverse(camProj));
        m_RaycastShader->SetMat4("invView", glm::inverse(camView));
        m_RaycastShader->SetMat4("invModel", glm::inverse(model));

        glBindImageTexture(0, m_GameTex->GetRendererID(), 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, m_OctreeSSBO);

        glDispatchCompute((m_ScreenSize.x + 7) / 8, (m_ScreenSize.y + 7) / 8, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);

        m_ScreenQuadShader->Bind();
        m_ScreenQuadShader->SetInt("tex", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_GameTex->GetRendererID());
        m_ScreenVA->Bind();
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

        m_Time += Time::GetDeltaTime();
    }

    void VoxelLayer::OnEvent(Event& e)
    {
        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<WindowResizeEvent>(SP_BIND_EVENT_FN(VoxelLayer::OnWindowResize));
    }

    bool VoxelLayer::OnWindowResize(WindowResizeEvent &e)
    {
        m_ScreenSize = glm::vec2(e.GetWidth(), e.GetHeight());
        return false;
    }

    void VoxelLayer::OnDetach()
    {

    }
}
