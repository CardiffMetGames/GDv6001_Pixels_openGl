#version 450 core

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

layout (location = 0) in vec3 vertexPos;
layout (location = 2) in vec2 vertexTexCoord;

out vec2 texCoord;

void main(void)
{
    texCoord = vertexTexCoord;
    gl_Position = projMatrix * viewMatrix * modelMatrix * vec4(vertexPos, 1.0);
}
