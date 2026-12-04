#pragma once

class VertexArray;
class Shader;
//class Material;

namespace Space
{
    struct RenderCommand
    {
        VertexArray* vertexArray;
        Shader* shader;
        //Material* material;
        glm::mat4 transform;
        glm::vec4 color;
    };

    struct TextRenderCommand
    {
        glm::vec4 color;
        glm::vec2 baselinePos;
        std::string text;

        glm::ivec4 scissor{0};
    };
}
