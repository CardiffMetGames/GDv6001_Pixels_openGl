#version 430 core
in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D tex; // Match the sampler uniform name in texture-directional.frag

void main() {
    vec4 col = texture(tex, TexCoord);
    if (col.a < 0.05) discard;
    FragColor = col;
}
