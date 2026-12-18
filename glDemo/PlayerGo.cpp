#include "PlayerGO.h"
#include "SandSimGO.h"
#include "Scene.h"
#include "Shader.h"
#include "helper.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <algorithm>

PlayerGO::PlayerGO()
{
    m_RP = RP_OPAQUE;
}

PlayerGO::~PlayerGO()
{
    if (m_texIdle) glDeleteTextures(1, &m_texIdle);
    if (m_texWalk) glDeleteTextures(1, &m_texWalk);
    if (m_texAir)  glDeleteTextures(1, &m_texAir);
}

void PlayerGO::Init(Scene* _scene)
{
    m_ShaderProg = _scene->GetShader(m_ShaderName)->GetProg();
    m_model = _scene->GetModel(m_ModelName);
    m_sim = dynamic_cast<SandSimGO*>(_scene->GetGameObject("SIMBOX"));

   //Model
    m_texIdle = BuildRobeTexture({
        ".....MMMM.....", "....MMMMMM....", "...MMMMMMMM...", "..MMMMMMMMMM..",
        "..MMSSHHHHHH..", "..MMSSHHHHHH..", "..MMSSHHHHHH..", "...MSSHHHHH...",
        "....MMMMMM....", "...SMMMMMMM...", "..SSMMMMMMKK..", "..SSMMMMMMKK..",
        "..SSMMMMMMMM..", "..BBBBBBBBBB..", "..BBBBBBBBBB..", "..SSMMMMMMMM..",
        "..SSMMMMMMMM..", ".SSSMMMMMMMM..", ".SSSMMMMMMMM..", "SSSSMMMMMMMM..",
        "SSS.MMMM.MMM..", "SS..MM....MM..", "....MM....MM..", "....MM....MM.."
        });

    m_texWalk = BuildRobeTexture({
        ".....MMMM.....", "....MMMMMM....", "...MMMMMMMM...", "..MMMMMMMMMM..",
        "..MMSSHHHHHH..", "..MMSSHHHHHH..", "..MMSSHHHHHH..", "...MSSHHHHH...",
        "....MMMMMM....", "...SMMMMMMM...", "..SSMMMMMMKK..", "..SSMMMMMMKK..",
        "..SSMMMMMMMM..", "..BBBBBBBBBB..", "..BBBBBBBBBB..", "..SSMMMMMMMM..",
        "..SSMMMMMMMM..", ".SSSMMMMMMMM..", ".SSSMMMMMMMM..", "SSSSMMMMMMMM..",
        "SSS.MMM..MMMM.", "SS.MM......MM.", "..MM........MM", ".MM.........MM"
        });

    m_texAir = BuildRobeTexture({
        ".....MMMM.....", "....MMMMMM....", "...MMMMMMMM...", "..MMMMMMMMMM..",
        "..MMSSHHHHHH..", "..MMSSHHHHHH..", "..MMSSHHHHHH..", "...MSSHHHHH...",
        "....MMMMMM....", "...SMMMMMMM...", "..SSMMMMMMKK..", "..SSMMMMMMKK..",
        "..SSMMMMMMMM..", "..BBBBBBBBBB..", "..BBBBBBBBBB..", "..SSMMMMMMMM..",
        "..SSMMMMMMMM..", ".SSSMMMMMMMMM.", "SSSSMMMMMMMMMM", "SSS.MMMMMMMM.M",
        "SS..MM....MM..", "....MM....MM..", "..............", ".............."
        });

    m_texture = m_texIdle;
}

GLuint PlayerGO::BuildRobeTexture(const std::vector<std::string>& rows)
{
    int h = static_cast<int>(rows.size());
    int w = static_cast<int>(rows[0].size());
    std::vector<uint8_t> pixels(w * h * 4, 0);

    for (int y = 0; y < h; y++)
    {
        const std::string& row = rows[h - 1 - y];
        for (int x = 0; x < w; x++)
        {
            int idx = (y * w + x) * 4;
            switch (row[x])
            {
            case 'M': pixels[idx] = 138; pixels[idx + 1] = 92;  pixels[idx + 2] = 168; pixels[idx + 3] = 255; break; // Purple robe
            case 'S': pixels[idx] = 98;  pixels[idx + 1] = 62;  pixels[idx + 2] = 125; pixels[idx + 3] = 255; break; // Robe shadow
            case 'H': pixels[idx] = 24;  pixels[idx + 1] = 18;  pixels[idx + 2] = 32;  pixels[idx + 3] = 255; break; // Dark hood face
            case 'B': pixels[idx] = 235; pixels[idx + 1] = 190; pixels[idx + 2] = 65;  pixels[idx + 3] = 255; break; // Gold sash
            case 'K': pixels[idx] = 235; pixels[idx + 1] = 195; pixels[idx + 2] = 165; pixels[idx + 3] = 255; break; // Hand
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

void PlayerGO::Tick(float _dt)
{
    float dt = std::min(_dt, 0.05f);
    GLFWwindow* window = glfwGetCurrentContext();

    if (window != nullptr && m_sim != nullptr)
    {
        float moveX = 0.0f;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            moveX -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            moveX += 1.0f;

        if (moveX < -0.01f) m_facingLeft = true;
        else if (moveX > 0.01f) m_facingLeft = false;

        m_velocity.x = moveX * m_moveSpeed;

        bool jumpDown = (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) ||
            (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) ||
            (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS);

        if (m_isGrounded && jumpDown && !m_jumpWasDown)
        {
            m_velocity.y = m_jumpForce;
            m_isGrounded = false;
        }
        m_jumpWasDown = jumpDown;

        m_velocity.y += m_gravity * dt;
        MoveHorizontal(m_velocity.x * dt);
        MoveVertical(m_velocity.y * dt);

     //Animation//
        if (!m_isGrounded)
        {
            m_texture = m_texAir;
        }
        else if (std::fabs(moveX) > 0.01f)
        {
            m_animTimer += dt * 10.0f;
            m_texture = (static_cast<int>(m_animTimer) % 2 == 0) ? m_texIdle : m_texWalk;
        }
        else
        {
            m_animTimer = 0.0f;
            m_texture = m_texIdle;
        }
    }

    ExampleGO::Tick(dt);
}

void PlayerGO::PreRender()
{
    ExampleGO::PreRender();
    GLint loc;
    if (Helper::SetUniformLocation(m_ShaderProg, "uFlipX", &loc))
        glUniform1i(loc, m_facingLeft ? 1 : 0);
    if (Helper::SetUniformLocation(m_ShaderProg, "uFlipY", &loc))
        glUniform1i(loc, 0);
}

void PlayerGO::MoveHorizontal(float deltaX)
{
    if (std::fabs(deltaX) < 1e-6f) return;
    glm::vec2 targetPos = glm::vec2(m_pos.x + deltaX, m_pos.y);

    if (!m_sim->IsBoxBlocked(targetPos, m_hitboxSize, false))
    {
        m_pos.x = targetPos.x;
        return;
    }
    for (int step = 1; step <= m_maxStepHeight; step++)
    {
        glm::vec2 steppedPos = targetPos + glm::vec2(0.0f, step * PixelSize);
        if (!m_sim->IsBoxBlocked(steppedPos, m_hitboxSize, false))
        {
            m_pos.x = steppedPos.x;
            m_pos.y = steppedPos.y;
            return;
        }
    }
    if (!m_sim->IsBoxBlocked(targetPos, m_hitboxSize, true))
    {
        m_pos.x = targetPos.x;
        return;
    }
    m_velocity.x = 0.0f;
}

void PlayerGO::MoveVertical(float deltaY)
{
    m_isGrounded = false;
    float footHeight = PixelSize * 2.0f;
    glm::vec2 footSize = glm::vec2(m_hitboxSize.x, footHeight);

    if (deltaY > 0.0f)
    {
        glm::vec2 targetPos = glm::vec2(m_pos.x, m_pos.y + deltaY);
        if (!m_sim->IsBoxBlocked(targetPos, m_hitboxSize, true))
            m_pos.y = targetPos.y;
        else
            m_velocity.y = 0.0f;
    }
    else if (deltaY < 0.0f)
    {
        glm::vec2 targetPos = glm::vec2(m_pos.x, m_pos.y + deltaY);
        glm::vec2 footCenter = targetPos - glm::vec2(0.0f, (m_hitboxSize.y - footHeight) * 0.5f);

        if (!m_sim->IsBoxBlocked(footCenter, footSize, false))
        {
            m_pos.y = targetPos.y;
        }
        else
        {
            // Step down 1 pixel at a time until flush with the floor so there's no hover gap
            while (true)
            {
                glm::vec2 stepPos = glm::vec2(m_pos.x, m_pos.y - PixelSize * 0.25f);
                glm::vec2 stepFoot = stepPos - glm::vec2(0.0f, (m_hitboxSize.y - footHeight) * 0.5f);
                if (m_sim->IsBoxBlocked(stepFoot, footSize, false))
                    break;
                m_pos.y = stepPos.y;
            }
            m_isGrounded = true;
            m_velocity.y = 0.0f;
        }
    }

    // Persistent ground check (1 sub-pixel below feet) so standing still never flickers m_isGrounded
    if (!m_isGrounded && m_velocity.y <= 0.0f)
    {
        glm::vec2 probeCenter = glm::vec2(m_pos.x, m_pos.y - PixelSize * 0.5f) - glm::vec2(0.0f, (m_hitboxSize.y - footHeight) * 0.5f);
        if (m_sim->IsBoxBlocked(probeCenter, footSize, false))
        {
            m_isGrounded = true;
            m_velocity.y = 0.0f;
        }
    }
}


