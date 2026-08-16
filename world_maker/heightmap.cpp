#include "heightmap.h"
#include <cmath>
#include <algorithm>
#include <memory>

// FastNoise2 - 内联 Simplex2D 实现
namespace FastNoise2 {
    class Simplex2D {
    public:
        Simplex2D() { SetSeed(1337); }
        Simplex2D(uint32_t seed) { SetSeed(seed); }

        void SetSeed(uint32_t seed) {
            m_seed = seed;
            for (int i = 0; i < 256; ++i)
                m_perm[i] = m_perm128[i] = static_cast<uint8_t>(i);
            
            uint32_t s = seed;
            for (int i = 255; i > 0; --i) {
                s = s * 1664525 + 1013904223;
                int j = s % (i + 1);
                std::swap(m_perm[i], m_perm[j]);
            }
            for (int i = 0; i < 256; ++i)
                m_perm[i + 256] = m_perm[i];
        }

        void SetFrequency(float freq) { m_frequency = freq; }

        float GetNoise(float x, float y) const {
            constexpr float F2 = 0.5f * (std::sqrt(3.0f) - 1.0f);
            constexpr float G2 = (3.0f - std::sqrt(3.0f)) / 6.0f;

            float s = (x + y) * F2;
            int i = static_cast<int>(std::floor(x + s));
            int j = static_cast<int>(std::floor(y + s));

            float t = (i + j) * G2;
            float X0 = i - t;
            float Y0 = j - t;

            float x0 = x - X0;
            float y0 = y - Y0;

            int i1, j1;
            if (x0 > y0) {
                i1 = 1; j1 = 0;
            } else {
                i1 = 0; j1 = 1;
            }

            float x1 = x0 - i1 + G2;
            float y1 = y0 - j1 + G2;
            float x2 = x0 - 1.0f + 2.0f * G2;
            float y2 = y0 - 1.0f + 2.0f * G2;

            int ii = i & 255;
            int jj = j & 255;

            float n0 = 0.5f - x0 * x0 - y0 * y0;
            float n1 = 0.5f - x1 * x1 - y1 * y1;
            float n2 = 0.5f - x2 * x2 - y2 * y2;

            float contrib0, contrib1, contrib2;

            if (n0 < 0) {
                contrib0 = 0.0f;
            } else {
                n0 *= n0;
                contrib0 = n0 * n0 * GradP(m_perm[ii + m_perm[jj]], x0, y0);
            }

            if (n1 < 0) {
                contrib1 = 0.0f;
            } else {
                n1 *= n1;
                contrib1 = n1 * n1 * GradP(m_perm[ii + i1 + m_perm[jj + j1]], x1, y1);
            }

            if (n2 < 0) {
                contrib2 = 0.0f;
            } else {
                n2 *= n2;
                contrib2 = n2 * n2 * GradP(m_perm[ii + 1 + m_perm[jj + 1]], x2, y2);
            }

            return 70.0f * (contrib0 + contrib1 + contrib2);
        }

    private:
        float GradP(uint8_t hash, float x, float y) const {
            uint8_t h = hash & 15;
            float u = h < 8 ? x : y;
            float v = h < 4 ? y : (h == 12 || h == 14 ? x : 0.0f);
            return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
        }

        uint32_t m_seed;
        float m_frequency = 1.0f;
        uint8_t m_perm[512];
        uint8_t m_perm128[256];
    };
}

// stb_image_write - PNG 导出
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

HeightmapGenerator::HeightmapGenerator(int width, int height, uint32_t seed)
    : m_width(width), m_height(height), m_seed(seed) {
}

HeightmapGenerator::~HeightmapGenerator() {
}

std::vector<float> HeightmapGenerator::Generate() {
    m_heightmap.resize(m_width * m_height);

    // 创建噪声实例（gorithm to FBM）
    auto noise = std::make_unique<FastNoise2::Simplex2D>(m_seed);
    noise->SetFrequency(0.005f); // 控制地形缩放

    for (int y = 0; y < m_height; ++y) {
        for (int x = 0; x < m_width; ++x) {
            float nx = static_cast<float>(x) * 0.005f;
            float ny = static_cast<float>(y) * 0.005f;
            
            float height = FBM(nx, ny, *noise);
            float mask = RadialMask(static_cast<float>(x), static_cast<float>(y));
            
            m_heightmap[y * m_width + x] = height * mask;
        }
    }

    return m_heightmap;
}

float HeightmapGenerator::FBM(float x, float y, const FastNoise2::Simplex2D& noise) const {
    constexpr int octaves = 6;
    constexpr float lacunarity = 2.0f;
    constexpr float persistence = 0.5f;

    float amplitude = 1.0f;
    float frequency = 1.0f;
    float total = 0.0f;
    float maxValue = 0.0f;

    for (int i = 0; i < octaves; ++i) {
        total += noise.GetNoise(x * frequency, y * frequency) * amplitude;
        maxValue += amplitude;
        amplitude *= persistence;
        frequency *= lacunarity;
    }

    // 归一化
    return total / maxValue;
}

float HeightmapGenerator::RadialMask(float x, float y) const {
    float cx = m_width / 2.0f;
    float cy = m_height / 2.0f;

    // 椭圆归一化距离
    float dx = (x - cx) / (cx * 0.8f);
    float dy = (y - cy) / (cy * 0.8f);

    float dist = std::sqrt(dx * dx + dy * dy);

    // 平滑过渡
    if (dist < 0.5f) return 1.0f;
    if (dist > 1.0f) return 0.0f;

    // smoothstep: s(t) = 6t^6 - 15t^4 + 10t^3
    float t = (dist - 0.5f) / 0.5f;
    return 1.0f - (6.0f * t * t * t * t * t * t 
                  - 15.0f * t * t * t * t 
                  + 10.0f * t * t * t);
}

bool HeightmapGenerator::ExportPNG(const std::string& path) const {
    if (m_heightmap.empty())
        return false;

    // 转换为 uint8 灰度图像
    std::vector<uint8_t> image(m_width * m_height);

    for (size_t i = 0; i < m_heightmap.size(); ++i) {
        float h = m_heightmap[i];
        h = (h + 1.0f) * 0.5f; // [-1, 1] -> [0, 1]
        h = std::max(0.0f, std::min(1.0f, h));
        image[i] = static_cast<uint8_t>(h * 255.0f);
    }

    int error = stbi_write_png(
        path.c_str(),
        m_width,
        m_height,
        1, // 灰度
        image.data(),
        m_width
    );

    return error != 0;
}

