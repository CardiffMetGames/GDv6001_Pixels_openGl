#include "SandSimGO.h"
#include "Scene.h"
#include "Shader.h"
#include <cstdlib>
#include <algorithm>

SandSimGO::SandSimGO()
{
    m_RP = RP_OPAQUE;
}

SandSimGO::~SandSimGO()
{
    if (m_simTextureID != 0)
    {
        glDeleteTextures(1, &m_simTextureID);
    }
}

void SandSimGO::Init(Scene* _scene)
{
    // Load shader and QUAD2D model (skip manifest texture since we generate our own)
    m_ShaderProg = _scene->GetShader(m_ShaderName)->GetProg();
    m_model = _scene->GetModel(m_ModelName);

    m_grid.resize(m_width * m_height, 0);
    m_rgbaBuffer.resize(m_width * m_height * 4, 255);

    // Create crisp pixel-art OpenGL texture (GL_NEAREST)
    glGenTextures(1, &m_simTextureID);
    glBindTexture(GL_TEXTURE_2D, m_simTextureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    m_texture = m_simTextureID;

    GenerateInitialStoneFloor();
    UploadGridToTexture();
}

void SandSimGO::GenerateInitialStoneFloor()
{
    // Fill bottom 16 rows with mineral-speckled STONE, leaving the rest as dark AIR (EMPTY)
    int floorHeight = 16;
    for (int y = 0; y < m_height; y++)
    {
        for (int x = 0; x < m_width; x++)
        {
            int idx = y * m_width + x;
            if (y < floorHeight)
            {
                uint32_t shade = static_cast<uint32_t>(std::rand() % 256);
                m_grid[idx] = (STONE & 0xFFu) | ((shade & 0xFFu) << 8);
            }
            else
            {
                m_grid[idx] = EMPTY;
            }
        }
    }
}

void SandSimGO::UploadGridToTexture()
{
    for (int i = 0; i < m_width * m_height; i++)
    {
        uint32_t cell = m_grid[i];
        uint8_t mat = static_cast<uint8_t>(cell & 0xFFu);
        uint8_t life = static_cast<uint8_t>((cell >> 8) & 0xFFu);

        uint8_t r = 14, g = 16, b = 20, a = 255; // Dark background AIR

        if (mat == STONE)
        {
            int delta = static_cast<int>((life / 255.0f) * 36.0f - 18.0f);
            r = static_cast<uint8_t>(std::min(255, std::max(0, 90 + delta)));
            g = static_cast<uint8_t>(std::min(255, std::max(0, 95 + delta)));
            b = static_cast<uint8_t>(std::min(255, std::max(0, 105 + delta)));
        }


        int p = i * 4;
        m_rgbaBuffer[p + 0] = r;
        m_rgbaBuffer[p + 1] = g;
        m_rgbaBuffer[p + 2] = b;
        m_rgbaBuffer[p + 3] = a;
    }

    glBindTexture(GL_TEXTURE_2D, m_simTextureID);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, GL_RGBA, GL_UNSIGNED_BYTE, m_rgbaBuffer.data());
}

void SandSimGO::PreRender()
{
    ExampleGO::PreRender();
}
