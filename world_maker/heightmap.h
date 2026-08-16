#pragma once

#include <vector>
#include <string>
#include <cstdint>

namespace FastNoise2 {
    class Simplex2D;
}

class HeightmapGenerator {
public:
    HeightmapGenerator(int width = 1024, int height = 1024, uint32_t seed = 42);
    ~HeightmapGenerator();

    // 生成高度图
    std::vector<float> Generate();

    // 导出为灰度 PNG
    bool ExportPNG(const std::string& path) const;

private:
    // FBM 噪声函数：叠加 6 个八度，lacunarity=2.0, persistence=0.5
    float FBM(float x, float y, const FastNoise2::Simplex2D& noise) const;

    // 径向椭圆 mask，使边缘高度降为 0（海洋）
    float RadialMask(float x, float y) const;

    int m_width;
    int m_height;
    uint32_t m_seed;
    std::vector<float> m_heightmap;
};
