#include "CaveGenerator.h"
#include "SandSimGO.h"
#include <cmath>
#include <algorithm>

float CaveGenerator::Hash2D(int x, int y, int s) const
{
    uint32_t n = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + static_cast<uint32_t>(s) * 1442695041u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return static_cast<float>((n ^ (n >> 16)) & 0x00FFFFFFu) / 16777216.0f;
}

float CaveGenerator::ValueNoise(float x, float y, int s) const
{
    int xi = static_cast<int>(std::floor(x));
    int yi = static_cast<int>(std::floor(y));
    float xf = x - xi;
    float yf = y - yi;

    float u = xf * xf * (3.0f - 2.0f * xf);
    float v = yf * yf * (3.0f - 2.0f * yf);

    float aa = Hash2D(xi, yi, s);
    float ba = Hash2D(xi + 1, yi, s);
    float ab = Hash2D(xi, yi + 1, s);
    float bb = Hash2D(xi + 1, yi + 1, s);

    float x1 = aa + u * (ba - aa);
    float x2 = ab + u * (bb - ab);
    return x1 + v * (x2 - x1);
}

glm::vec2 CaveGenerator::GenerateCaves(std::vector<uint32_t>& grid, int width, int height, glm::vec2 simPos)
{
    if (randomSeedOnPlay)
    {
        std::random_device rd;
        seed = static_cast<int>(rd() % 99999 + 1);
    }

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> offsetDist(-10000, 10000);
    std::uniform_int_distribution<int> byteDist(0, 255);
    std::uniform_real_distribution<float> chanceDist(0.0f, 1.0f);

    float offsetX = static_cast<float>(offsetDist(rng));
    float offsetY = static_cast<float>(offsetDist(rng));

    int spawnGridX = width / 4;
    int spawnGridY = static_cast<int>(std::round(height * 0.72f));
    float spawnRadius = 14.0f;

    for (int y = 0; y < height; y++)
    {
        for (int x = 0; x < width; x++)
        {
            int idx = y * width + x;

            if (x < 3 || x >= width - 3 || y < 3 || y >= height - 3)
            {
                grid[idx] = Pack(SandSimGO::STONE, static_cast<uint8_t>(byteDist(rng)));
                continue;
            }

            float dx = static_cast<float>(x - spawnGridX);
            float dy = static_cast<float>(y - spawnGridY);
            if (std::sqrt(dx * dx + dy * dy) < spawnRadius)
            {
                if (y < spawnGridY - 6)
                    grid[idx] = Pack(SandSimGO::STONE, static_cast<uint8_t>(byteDist(rng)));
                else
                    grid[idx] = SandSimGO::EMPTY;
                continue;
            }

            float n1 = ValueNoise((x + offsetX) * noiseScale, (y + offsetY) * noiseScale, seed);
            float n2 = ValueNoise((x + offsetX) * (noiseScale * 2.2f), (y + offsetY) * (noiseScale * 2.2f), seed + 17) * 0.35f;
            float combined = (n1 + n2) / 1.35f;

            if (combined > caveOpenness)
            {
                grid[idx] = SandSimGO::EMPTY;
            }
            else
            {
                if (combined > caveOpenness - 0.035f && chanceDist(rng) < 0.35f)
                    grid[idx] = Pack(SandSimGO::SAND, static_cast<uint8_t>(byteDist(rng)));
                else
                    grid[idx] = Pack(SandSimGO::STONE, static_cast<uint8_t>(byteDist(rng)));
            }
        }
    }

    FillPools(grid, width, height, rng);
    BuildWoodenBridges(grid, width, height);

    float worldX = simPos.x + (spawnGridX - width * 0.5f) / 16.0f;
    float worldY = simPos.y + (spawnGridY - height * 0.5f) / 16.0f;
    return glm::vec2(worldX, worldY);
}

void CaveGenerator::FillPools(std::vector<uint32_t>& grid, int width, int height, std::mt19937& rng)
{
    std::uniform_real_distribution<float> chanceDist(0.0f, 1.0f);
    std::uniform_int_distribution<int> depthDist(3, 6);

    for (int y = 5; y < height - 12; y++)
    {
        for (int x = 5; x < width - 5; x++)
        {
            if (GetId(grid[y * width + x]) != SandSimGO::EMPTY) continue;
            if (GetId(grid[(y - 1) * width + x]) != SandSimGO::STONE) continue;

            int leftWall = x;
            while (leftWall > 3 && GetId(grid[y * width + leftWall]) == SandSimGO::EMPTY)
                leftWall--;

            int rightWall = x;
            while (rightWall < width - 4 && GetId(grid[y * width + rightWall]) == SandSimGO::EMPTY)
                rightWall++;

            int basinWidth = rightWall - leftWall - 1;
            if (basinWidth < 6 || basinWidth > 32) continue;

            bool sealedFloor = true;
            for (int bx = leftWall + 1; bx < rightWall; bx++)
            {
                if (GetId(grid[(y - 1) * width + bx]) == SandSimGO::EMPTY)
                {
                    sealedFloor = false;
                    break;
                }
            }

            if (!sealedFloor || chanceDist(rng) > waterPoolChance)
            {
                x = rightWall;
                continue;
            }

            bool isAcid = (y < height / 2) && (chanceDist(rng) < acidPoolChance);
            uint8_t liquidId = isAcid ? SandSimGO::ACID : SandSimGO::WATER;
            uint8_t liquidLife = isAcid ? 4 : 0;
            int depth = depthDist(rng);

            for (int dy = 0; dy < depth; dy++)
            {
                int py = y + dy;
                if (py >= height - 4) break;
                for (int bx = leftWall + 1; bx < rightWall; bx++)
                {
                    if (GetId(grid[py * width + bx]) == SandSimGO::EMPTY)
                        grid[py * width + bx] = Pack(liquidId, liquidLife);
                }
            }

            x = rightWall;
        }
    }
}

void CaveGenerator::BuildWoodenBridges(std::vector<uint32_t>& grid, int width, int height)
{
    for (int y = 12; y < height - 10; y += 5)
    {
        for (int x = 6; x < width - 6; x++)
        {
            if (GetId(grid[y * width + x]) != SandSimGO::STONE) continue;
            if (GetId(grid[y * width + (x + 1)]) != SandSimGO::EMPTY) continue;

            int endX = x + 1;
            while (endX < width - 4 && GetId(grid[y * width + endX]) == SandSimGO::EMPTY)
                endX++;

            int gapWidth = endX - (x + 1);
            if (gapWidth < minBridgeWidth || gapWidth > maxBridgeWidth) continue;
            if (GetId(grid[y * width + endX]) != SandSimGO::STONE) continue;

            bool validChasm = true;
            for (int bx = x + 1; bx < endX; bx++)
            {
                if (GetId(grid[(y + 2) * width + bx]) != SandSimGO::EMPTY ||
                    GetId(grid[(y - 2) * width + bx]) == SandSimGO::STONE)
                {
                    validChasm = false;
                    break;
                }
            }

            if (!validChasm) continue;

            for (int bx = x; bx <= endX; bx++)
            {
                grid[y * width + bx] = Pack(SandSimGO::WOOD, 0);
                if (GetId(grid[(y - 1) * width + bx]) == SandSimGO::EMPTY)
                    grid[(y - 1) * width + bx] = Pack(SandSimGO::WOOD, 0);
            }

            x = endX + 4;
        }
    }
}
