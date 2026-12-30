#include "WandGO.h"
#include "PlayerGO.h"
#include "Camera.h"
#include "Scene.h"
#include "Shader.h"
#include "helper.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <vector>
#include <string>

WandGO::WandGO()
{
    m_RP = RP_OPAQUE;
}

WandGO::~WandGO()
{
    if (m_wandTex) glDeleteTextures(1, &m_wandTex);
}

void WandGO::Init(Scene* _scene)
{
    m_ShaderProg = _scene->GetShader(m_ShaderName)->GetProg();
    m_model = _scene->GetModel(m_ModelName);
    m_player = dynamic_cast<PlayerGO*>(_scene->GetGameObject("PLAYER"));
    m_camera = _scene->GetCamera("CAM1");

    m_wandTex = BuildWandTexture();
    m_texture = m_wandTex;
}

GLuint WandGO::BuildWandTexture()
{
    std::vector<std::string> pattern = {
        "GGWWWWWW..",
        "GGWWWWWWTT",
        "GGWWWWWW.."
    };

    int h = static_cast<int>(pattern.size());
    int w = static_cast<int>(pattern[0].size());
    std::vector<uint8_t> pixels(w * h * 4, 0);

    for (int y = 0; y < h; y++)
    {
        const std::string& row = pattern[h - 1 - y];
        for (int x = 0; x < w; x++)
        {
            int idx = (y * w + x) * 4;
            switch (row[x])
            {
            case 'G': pixels[idx] = 235; pixels[idx + 1] = 195; pixels[idx + 2] = 70;  pixels[idx + 3] = 255; break; 
            case 'W': pixels[idx] = 150; pixels[idx + 1] = 95;  pixels[idx + 2] = 50;  pixels[idx + 3] = 255; break;
            case 'T': pixels[idx] = 80;  pixels[idx + 1] = 220; pixels[idx + 2] = 255; pixels[idx + 3] = 255; break; 
            default:  pixels[idx + 3] = 0; break;
            }
        }
    }

    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    return texID;
}

void WandGO::Tick(float _dt)
{
    GLFWwindow* window = glfwGetCurrentContext();
    if (window == nullptr || m_player == nullptr || m_camera == nullptr) return;

    int winW, winH;
    double mouseX, mouseY;
    glfwGetWindowSize(window, &winW, &winH);
    glfwGetCursorPos(window, &mouseX, &mouseY);

    if (winW <= 0 || winH <= 0) return;

  
    float ndcX = (2.0f * static_cast<float>(mouseX) / static_cast<float>(winW)) - 1.0f;
    float ndcY = 1.0f - (2.0f * static_cast<float>(mouseY) / static_cast<float>(winH));

    glm::mat4 invVP = glm::inverse(m_camera->GetProj() * m_camera->GetView());
    glm::vec4 worldPos4 = invVP * glm::vec4(ndcX, ndcY, 0.0f, 1.0f);
    glm::vec2 mouseWorld = glm::vec2(worldPos4.x, worldPos4.y);

    glm::vec2 playerPos = m_player->GetPosition2D();
    glm::vec2 toCursor = mouseWorld - playerPos;
    if (glm::length(toCursor) > 0.001f)
        m_aimDir = glm::normalize(toCursor);

    m_aimingLeft = (m_aimDir.x < 0.0f);
    m_player->SetFacingLeft(m_aimingLeft);

   
    glm::vec2 handPos = playerPos + glm::vec2(m_aimingLeft ? -0.12f : 0.12f, -0.05f);
    float angleRad = std::atan2(m_aimDir.y, m_aimDir.x);

  
    float halfLen = m_scale.x * 0.35f;
    glm::vec2 centerPos = handPos + m_aimDir * halfLen;
    m_pos = glm::vec3(centerPos.x, centerPos.y, 0.05f); 
    m_tipWorldPos = handPos + m_aimDir * (m_scale.x * 0.85f);

    m_worldMatrix = glm::translate(glm::mat4(1.0f), m_pos);
    m_worldMatrix = glm::rotate(m_worldMatrix, angleRad, glm::vec3(0.0f, 0.0f, 1.0f));
    m_worldMatrix = glm::scale(m_worldMatrix, glm::vec3(m_scale));
}

void WandGO::PreRender()
{
    ExampleGO::PreRender();
    GLint loc;
    if (Helper::SetUniformLocation(m_ShaderProg, "uFlipX", &loc))
        glUniform1i(loc, 0);
    if (Helper::SetUniformLocation(m_ShaderProg, "uFlipY", &loc))
        glUniform1i(loc, m_aimingLeft ? 1 : 0);
}
