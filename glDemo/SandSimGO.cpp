#include "SandSimGO.h"
#include "WandGO.h"
#include "Scene.h"
#include "Shader.h"
#include "helper.h"
#include "CaveGenerator.h"
#include "PlayerGo.h"
#include <GLFW/glfw3.h>
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <algorithm>


SandSimGO::SandSimGO()
{
    m_RP = RP_OPAQUE;
}

SandSimGO::~SandSimGO()
{
    if (m_gridSSBO) glDeleteBuffers(1, &m_gridSSBO);
    if (m_simTextureID) glDeleteTextures(1, &m_simTextureID);
    if (m_lightTexA) glDeleteTextures(1, &m_lightTexA);
    if (m_lightTexB) glDeleteTextures(1, &m_lightTexB);
    if (m_gridOpsProg) glDeleteProgram(m_gridOpsProg);
    if (m_lightingProg) glDeleteProgram(m_lightingProg);
    for (GLuint prog : m_elementProgs)
        if (prog) glDeleteProgram(prog);
}

GLuint SandSimGO::CompileComputeShader(const std::string& filepath)
{
    std::ifstream file(filepath);
    if (!file.is_open())
    {
        std::cout << "Failed to open compute shader: " << filepath << std::endl;
        return 0;
    }

    std::stringstream ss;
    ss << file.rdbuf();
    std::string srcStr = ss.str();
    const char* src = srcStr.c_str();

    GLuint cs = glCreateShader(GL_COMPUTE_SHADER);
    glShaderSource(cs, 1, &src, nullptr);
    glCompileShader(cs);

    GLint success;
    glGetShaderiv(cs, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char log[1024];
        glGetShaderInfoLog(cs, 1024, nullptr, log);
        std::cout << "Compute compile error (" << filepath << "):\n" << log << std::endl;
        glDeleteShader(cs);
        return 0;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, cs);
    glLinkProgram(prog);
    glDeleteShader(cs);
    return prog;
}

void SandSimGO::Init(Scene* _scene)
{
    m_ShaderProg = _scene->GetShader(m_ShaderName)->GetProg();
    m_model = _scene->GetModel(m_ModelName);
    m_wand = dynamic_cast<WandGO*>(_scene->GetGameObject("WAND"));


    int totalCells = m_width * m_height;
    m_cpuGridCopy.resize(totalCells, 0);

    CaveGenerator caveGen;
    glm::vec2 safeSpawn = caveGen.GenerateCaves(m_cpuGridCopy, m_width, m_height, glm::vec2(m_pos.x, m_pos.y));

    PlayerGO* playerObj = dynamic_cast<PlayerGO*>(_scene->GetGameObject("PLAYER"));
    if (playerObj != nullptr)
    {
        playerObj->SetPosition2D(safeSpawn);
    }




    glGenBuffers(1, &m_gridSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_gridSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, totalCells * sizeof(uint32_t), m_cpuGridCopy.data(), GL_DYNAMIC_COPY);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_gridSSBO);

 
    glGenTextures(1, &m_simTextureID);
    glBindTexture(GL_TEXTURE_2D, m_simTextureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, m_width, m_height);
    m_texture = m_simTextureID;

    
    auto createLightTex = [&]() {
        GLuint tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA16F, m_width, m_height);
        return tex;
        };
    m_lightTexA = createLightTex();
    m_lightTexB = createLightTex();


    m_gridOpsProg = CompileComputeShader("Assets\\Shaders\\grid_ops.comp");
    m_lightingProg = CompileComputeShader("Assets\\Shaders\\lighting.comp");

    GLuint sandProg = CompileComputeShader("Assets\\Shaders\\sand.comp");
    m_waterProg = CompileComputeShader("Assets\\Shaders\\water.comp");
    GLuint woodProg = CompileComputeShader("Assets\\Shaders\\wood.comp");
    GLuint fireProg = CompileComputeShader("Assets\\Shaders\\fire.comp");
    GLuint steamProg = CompileComputeShader("Assets\\Shaders\\steam.comp");
    GLuint smokeProg = CompileComputeShader("Assets\\Shaders\\smoke.comp");
    GLuint acidProg = CompileComputeShader("Assets\\Shaders\\acid.comp");

    m_elementProgs = { sandProg, m_waterProg, woodProg, fireProg, steamProg, smokeProg, acidProg };

  
    RunLightingAndRenderGPU();
}

void SandSimGO::GenerateInitialStoneFloor()
{
    int floorHeight = 16;
    for (int y = 0; y < m_height; y++)
    {
        for (int x = 0; x < m_width; x++)
        {
            int idx = y * m_width + x;
            if (y < floorHeight)
            {
                uint32_t shade = static_cast<uint32_t>(std::rand() % 256);
                m_cpuGridCopy[idx] = (STONE & 0xFFu) | ((shade & 0xFFu) << 8);
            }
            else
            {
                m_cpuGridCopy[idx] = EMPTY;
            }
        }
    }
}

void SandSimGO::Tick(float _dt)
{
    float dt = std::min(_dt, 0.05f);

    HandleInput(dt);
    UpdateElementStreams(dt);

    m_tickTimer += dt;
    if (m_tickTimer >= m_tickInterval)
    {
        m_tickTimer -= m_tickInterval;
        StepSimulationGPU();
        SyncGridFromGPU();
    }

    RunLightingAndRenderGPU();
    ExampleGO::Tick(dt);
}

void SandSimGO::HandleInput(float dt)
{
    GLFWwindow* window = glfwGetCurrentContext();
    if (!window) return;

    // Select element with keys 1-6
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) m_selectedBrush = SAND;
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) m_selectedBrush = STONE;
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) m_selectedBrush = WATER;
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) m_selectedBrush = WOOD;
    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS) m_selectedBrush = FIRE;
    if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS) m_selectedBrush = ACID;

    bool leftDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    bool rightDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;

    if (!leftDown && !rightDown && !eDown) return;

    uint8_t mat = eDown ? WATER : (rightDown ? STONE : m_selectedBrush);
    bool shiftHeld = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

 
    if (m_wand == nullptr || shiftHeld)
    {
        int winW, winH;
        double mx, my;
        glfwGetWindowSize(window, &winW, &winH);
        glfwGetCursorPos(window, &mx, &my);
        if (winW <= 0 || winH <= 0) return;

        float worldX = ((static_cast<float>(mx) / winW) - 0.5f) * 16.0f;
        float worldY = (0.5f - (static_cast<float>(my) / winH)) * 9.0f;

        int cx = static_cast<int>(std::round((worldX - m_pos.x) * 16.0f + m_width * 0.5f));
        int cy = static_cast<int>(std::round((worldY - m_pos.y) * 16.0f + m_height * 0.5f));

        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_gridSSBO);
        glUseProgram(m_gridOpsProg);
        glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Width"), m_width);
        glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Height"), m_height);
        glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Frame"), m_frameCounter);
        glUniform1i(glGetUniformLocation(m_gridOpsProg, "_OpMode"), 0);
        glUniform2i(glGetUniformLocation(m_gridOpsProg, "_BrushCenter"), cx, cy);
        glUniform1i(glGetUniformLocation(m_gridOpsProg, "_BrushRadius"), m_brushRadius);
        glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_BrushMaterial"), mat);

        glDispatchCompute((m_width + 7) / 8, (m_height + 7) / 8, 1);
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
        return;
    }

   
    glm::vec2 tipPos = m_wand->GetTipWorldPos();
    glm::vec2 baseDir = m_wand->GetAimDir();

    for (int i = 0; i < 4; i++)
    {
        float spreadRad = ((static_cast<float>(std::rand()) / RAND_MAX) * 16.0f - 8.0f) * 0.0174533f;
        float c = std::cos(spreadRad);
        float s = std::sin(spreadRad);
        glm::vec2 dir(baseDir.x * c - baseDir.y * s, baseDir.x * s + baseDir.y * c);
        float speed = 8.0f * (0.85f + (static_cast<float>(std::rand()) / RAND_MAX) * 0.3f);

        m_activeStreams.push_back({ tipPos + dir * 0.15f, dir * speed, mat, 0.25f });
    }
}

void SandSimGO::UpdateElementStreams(float dt)
{
    if (m_activeStreams.empty() || !m_gridOpsProg) return;

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_gridSSBO);
    glUseProgram(m_gridOpsProg);
    glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Width"), m_width);
    glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Height"), m_height);
    glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Frame"), m_frameCounter);
    glUniform1i(glGetUniformLocation(m_gridOpsProg, "_OpMode"), 0);

    for (int i = static_cast<int>(m_activeStreams.size()) - 1; i >= 0; i--)
    {
        auto& p = m_activeStreams[i];
        p.velocity.y -= 16.0f * dt;
        glm::vec2 nextPos = p.worldPos + p.velocity * dt;
        p.life -= dt;

        int gx = static_cast<int>(std::round((nextPos.x - m_pos.x) * 16.0f + m_width * 0.5f));
        int gy = static_cast<int>(std::round((nextPos.y - m_pos.y) * 16.0f + m_height * 0.5f));

        if (gx < 1 || gx >= m_width - 1 || gy < 1 || gy >= m_height - 1)
        {
            m_activeStreams.erase(m_activeStreams.begin() + i);
            continue;
        }

        bool hitCell = (m_cpuGridCopy[gy * m_width + gx] & 0xFFu) != EMPTY;
        if (hitCell || p.life <= 0.0f)
        {
            glm::vec2 spawnPos = hitCell ? p.worldPos : nextPos;
            int sx = std::min(m_width - 2, std::max(1, static_cast<int>(std::round((spawnPos.x - m_pos.x) * 16.0f + m_width * 0.5f))));
            int sy = std::min(m_height - 2, std::max(1, static_cast<int>(std::round((spawnPos.y - m_pos.y) * 16.0f + m_height * 0.5f))));
            glUniform2i(glGetUniformLocation(m_gridOpsProg, "_BrushCenter"), sx, sy);
            glUniform1i(glGetUniformLocation(m_gridOpsProg, "_BrushRadius"), std::max(1, m_brushRadius));
            glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_BrushMaterial"), p.material);
            glDispatchCompute((m_width + 7) / 8, (m_height + 7) / 8, 1);
            m_activeStreams.erase(m_activeStreams.begin() + i);
        }
        else
        {
            p.worldPos = nextPos;
        }
    }
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}
void SandSimGO::StepSimulationGPU()
{
    m_frameCounter++;
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_gridSSBO);
    int blockGroupsX = ((m_width / 2) + 7) / 8;
    int blockGroupsY = ((m_height / 2) + 7) / 8;
    const int offsets[4][2] = { {0, 0}, {1, 1}, {1, 0}, {0, 1} };
    int startPass = static_cast<int>(m_frameCounter % 4);
    for (int p = 0; p < 4; p++)
    {
        int ox = offsets[(startPass + p) % 4][0];
        int oy = offsets[(startPass + p) % 4][1];
        for (GLuint prog : m_elementProgs)
        {
            if (!prog) continue;
            glUseProgram(prog);
            glUniform1ui(glGetUniformLocation(prog, "_Width"), m_width);
            glUniform1ui(glGetUniformLocation(prog, "_Height"), m_height);
            glUniform2i(glGetUniformLocation(prog, "_BlockOffset"), ox, oy);
           
            int repeats = (prog == m_waterProg) ? 3 : 1;
            for (int r = 0; r < repeats; r++)
            {
                glUniform1ui(glGetUniformLocation(prog, "_Frame"), m_frameCounter + r);
                glDispatchCompute(blockGroupsX, blockGroupsY, 1);
                glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
            }
        }
    }
}
void SandSimGO::RunLightingAndRenderGPU()
{
    int groupsX = (m_width + 7) / 8;
    int groupsY = (m_height + 7) / 8;
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_gridSSBO);
   
    if (m_lightingProg)
    {
        int wandPxX = -100, wandPxY = -100;
        if (m_wand)
        {
            glm::vec2 tip = m_wand->GetTipWorldPos();
            wandPxX = static_cast<int>(std::round((tip.x - m_pos.x) * 16.0f + m_width * 0.5f));
            wandPxY = static_cast<int>(std::round((tip.y - m_pos.y) * 16.0f + m_height * 0.5f));
        }
        glUseProgram(m_lightingProg);
        glUniform1ui(glGetUniformLocation(m_lightingProg, "_Width"), m_width);
        glUniform1ui(glGetUniformLocation(m_lightingProg, "_Height"), m_height);
        glUniform2i(glGetUniformLocation(m_lightingProg, "_WandPixelPos"), wandPxX, wandPxY);
        glUniform1i(glGetUniformLocation(m_lightingProg, "_PassMode"), 0);
        glBindImageTexture(2, m_lightTexA, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
        glDispatchCompute(groupsX, groupsY, 1);
        glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
        glUniform1i(glGetUniformLocation(m_lightingProg, "_PassMode"), 1);
        for (int i = 0; i < 20; i++)
        {
            glBindImageTexture(1, m_lightTexA, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
            glBindImageTexture(2, m_lightTexB, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
            glDispatchCompute(groupsX, groupsY, 1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
            std::swap(m_lightTexA, m_lightTexB);
        }
    }
  
    if (m_gridOpsProg)
    {
        glUseProgram(m_gridOpsProg);
        glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Width"), m_width);
        glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Height"), m_height);
        glUniform1i(glGetUniformLocation(m_gridOpsProg, "_OpMode"), 2);
        glBindImageTexture(0, m_simTextureID, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);
        glBindImageTexture(1, m_lightTexA, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA16F);
        glDispatchCompute(groupsX, groupsY, 1);
        glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);
    }
}
void SandSimGO::SyncGridFromGPU()
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_gridSSBO);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, m_cpuGridCopy.size() * sizeof(uint32_t), m_cpuGridCopy.data());
}
void SandSimGO::DisplaceSandFromBox(glm::vec2 worldCenter, glm::vec2 worldSize)
{
    if (!m_gridOpsProg) return;
    glm::vec2 localMin = (worldCenter - worldSize * 0.5f) - glm::vec2(m_pos.x, m_pos.y);
    glm::vec2 localMax = (worldCenter + worldSize * 0.5f) - glm::vec2(m_pos.x, m_pos.y);
    int minX = std::min(m_width - 1, std::max(0, static_cast<int>(std::floor(localMin.x * 16.0f + m_width * 0.5f))));
    int maxX = std::min(m_width - 1, std::max(0, static_cast<int>(std::floor(localMax.x * 16.0f + m_width * 0.5f))));
    int minY = std::min(m_height - 1, std::max(0, static_cast<int>(std::floor(localMin.y * 16.0f + m_height * 0.5f))));
    int maxY = std::min(m_height - 1, std::max(0, static_cast<int>(std::floor(localMax.y * 16.0f + m_height * 0.5f))));
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_gridSSBO);
    glUseProgram(m_gridOpsProg);
    glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Width"), m_width);
    glUniform1ui(glGetUniformLocation(m_gridOpsProg, "_Height"), m_height);
    glUniform1i(glGetUniformLocation(m_gridOpsProg, "_OpMode"), 1);
    glUniform4i(glGetUniformLocation(m_gridOpsProg, "_PlayerBounds"), minX, minY, maxX, maxY);
    glDispatchCompute((m_width + 7) / 8, (m_height + 7) / 8, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}
void SandSimGO::PreRender()
{
    ExampleGO::PreRender();
    GLint loc;
    if (Helper::SetUniformLocation(m_ShaderProg, "uFlipX", &loc))
        glUniform1i(loc, 0);
    if (Helper::SetUniformLocation(m_ShaderProg, "uFlipY", &loc))
        glUniform1i(loc, 0);
}
bool SandSimGO::IsBoxBlocked(glm::vec2 worldCenter, glm::vec2 worldSize, bool stoneOnly) const
{
    if (m_cpuGridCopy.empty()) return false;
    glm::vec2 localMin = (worldCenter - worldSize * 0.5f) - glm::vec2(m_pos.x, m_pos.y);
    glm::vec2 localMax = (worldCenter + worldSize * 0.5f) - glm::vec2(m_pos.x, m_pos.y);
    int rawMinX = static_cast<int>(std::floor(localMin.x * 16.0f + m_width * 0.5f));
    int rawMaxX = static_cast<int>(std::floor(localMax.x * 16.0f + m_width * 0.5f));
    int rawMinY = static_cast<int>(std::floor(localMin.y * 16.0f + m_height * 0.5f));
    int rawMaxY = static_cast<int>(std::floor(localMax.y * 16.0f + m_height * 0.5f));
    if (rawMinX < 0 || rawMaxX >= m_width || rawMinY < 0 || rawMaxY >= m_height)
        return true;
    for (int y = rawMinY; y <= rawMaxY; y++)
    {
        for (int x = rawMinX; x <= rawMaxX; x++)
        {
            uint8_t cell = static_cast<uint8_t>(m_cpuGridCopy[y * m_width + x] & 0xFFu);
            if (stoneOnly ? (cell == STONE || cell == WOOD) : (cell == STONE || cell == WOOD || cell == SAND))
                return true;
        }
    }
    return false;
}