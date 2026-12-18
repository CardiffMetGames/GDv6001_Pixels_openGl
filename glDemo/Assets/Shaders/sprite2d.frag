#version 450 core

layout(binding = 0) uniform sampler2D tex;

in vec2 texCoord;
layout (location = 0) out vec4 fragColour;

void main(void)
{
    vec4 col = texture2D(tex, texCoord);
    if (col.a < 0.05) discard;
    fragColour = col;
}
