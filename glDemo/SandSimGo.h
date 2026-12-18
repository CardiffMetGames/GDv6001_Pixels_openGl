
#pragma once
#include "ExampleGO.h"
#include <vector>
#include <cstdint>

class SandSimGO : public ExampleGO {
public:
    SandSimGO();
    ~SandSimGO();

    void Init(Scene* _scene) override;
    void PreRender() override;
    bool IsBoxBlocked(glm::vec2 worldCenter, glm::vec2 worldSize, bool stoneOnly = false) const;


    // Elements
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
    const std::vector<uint32_t>& GetGrid() const { return m_grid; }

    void UploadGridToTexture();

private:
    int m_width = 256;
    int m_height = 144;
    GLuint m_simTextureID = 0;

    std::vector<uint32_t> m_grid;
    std::vector<uint8_t> m_rgbaBuffer;

    void GenerateInitialStoneFloor();
};
