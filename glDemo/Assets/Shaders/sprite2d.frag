#version 450 core

layout(binding = 0) uniform sampler2D tex;

uniform int uFlipX;
uniform int uFlipY;

in vec2 texCoord;
layout (location = 0) out vec4 fragColour;

void main(void)
{
    vec2 uv = texCoord;
    if (uFlipX != 0) uv.x = 1.0 - uv.x;
    if (uFlipY != 0) uv.y = 1.0 - uv.y;

    vec4 col = texture2D(tex, uv);
    if (col.a < 0.05) discard;
    fragColour = col;
}