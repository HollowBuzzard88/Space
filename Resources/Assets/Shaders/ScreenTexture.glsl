#type vertex
#version 460 core
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inTexCoords;

out vec2 TexCoords;

void main()
{
    TexCoords = inTexCoords;
    gl_Position = vec4(inPos, 1.0);
}

#type fragment
#version 460 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D tex;

void main()
{
    vec3 texCol = texture(tex, TexCoords).rgb;
    FragColor = vec4(texCol, 1.0);
}
