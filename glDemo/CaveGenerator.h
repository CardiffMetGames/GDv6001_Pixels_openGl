#pragma once
#include <vector>
#include <cstdint>
#include <random>
#include <glm/glm.hpp>

class CaveGenerator {
public:
    int seed = 0;
    bool randomSeedOnPlay = true;
    float noiseScale = 0.065f;
    float caveOpenness = 0.48f;
    float waterPoolChance = 0.45f;
    float acidPoolChance = 0.15f;
    int minBridgeWidth = 8;
    int maxBridgeWidth = 22;

    glm::vec2 GenerateCaves(std::vector<uint32_t>& grid, int width, int height, glm::vec2 simPos);

private:
    static uint32_t Pack(uint8_t id, uint8_t life) { return (id & 0xFFu) | ((static_cast<uint32_t>(life) & 0xFFu) << 8); }
    static uint8_t GetId(uint32_t cell) { return static_cast<uint8_t>(cell & 0xFFu); }

    float Hash2D(int x, int y, int s) const;
    float ValueNoise(float x, float y, int s) const;
    void FillPools(std::vector<uint32_t>& grid, int width, int height, std::mt19937& rng);
    void BuildWoodenBridges(std::vector<uint32_t>& grid, int width, int height);
};

