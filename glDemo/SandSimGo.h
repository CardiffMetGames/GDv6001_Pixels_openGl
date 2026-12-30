#pragma once
#include "ExampleGO.h"
#include <vector>
#include <string>
#include <cstdint>

class WandGO;

class SandSimGO : public ExampleGO {
public:
    SandSimGO();
    ~SandSimGO();

    void Init(Scene* _scene) override;
    void Tick(float _dt) override;
    void PreRender() override;

    static constexpr uint8_t EMPTY = 0;
    static constexpr uint8_t STONE = 1;
    static constexpr uint8_t SAND = 2;
    static constexpr uint8_t WATER = 3;
    static constexpr uint8_t WOOD = 4;
    static constexpr uint8_t FIRE = 5;
    static constexpr uint8_t STEAM = 6;
    static constexpr uint8_t SMOKE = 7;
    static constexpr uint8_t ACID = 8;

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }
    GLuint GetLightTextureID() const { return m_lightTexA; }

    bool IsBoxBlocked(glm::vec2 worldCenter, glm::vec2 worldSize, bool stoneOnly = false) const;
    void DisplaceSandFromBox(glm::vec2 worldCenter, glm::vec2 worldSize);

private:
    struct ElementStreamParticle {
        glm::vec2 worldPos;
        glm::vec2 velocity;
        uint8_t material;
        float life;
    };

    int m_width = 256;
    int m_height = 144;
    int m_brushRadius = 2;
    float m_tickInterval = 0.025f;
    float m_tickTimer = 0.0f;
    uint32_t m_frameCounter = 0;
    uint8_t m_selectedBrush = SAND;

   
    GLuint m_gridSSBO = 0;
    GLuint m_simTextureID = 0;
    GLuint m_lightTexA = 0;
    GLuint m_lightTexB = 0;

   
    GLuint m_gridOpsProg = 0;
    GLuint m_lightingProg = 0;
    std::vector<GLuint> m_elementProgs;
    GLuint m_waterProg = 0;

    WandGO* m_wand = nullptr;
    std::vector<uint32_t> m_cpuGridCopy;
    std::vector<ElementStreamParticle> m_activeStreams;

    GLuint CompileComputeShader(const std::string& filepath);
    void GenerateInitialStoneFloor();
    void HandleInput(float dt);
    void UpdateElementStreams(float dt);
    void StepSimulationGPU();
    void RunLightingAndRenderGPU();
    void SyncGridFromGPU();
};

