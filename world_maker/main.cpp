#include "heightmap.h"
#include <iostream>

int main() {
    // 创建高度图生成器（1024x1024，随机种子 42）
    HeightmapGenerator generator(1024, 1024, 42);

    std::cout << "Generating heightmap..." << std::endl;
    auto heightmap = generator.Generate();
    std::cout << "Heightmap generated: " << heightmap.size() << " samples" << std::endl;

    // 导出为 PNG
    std::cout << "Exporting to heightmap.png..." << std::endl;
    if (generator.ExportPNG("heightmap.png")) {
        std::cout << "Success! Heightmap saved to heightmap.png" << std::endl;
    } else {
        std::cerr << "Failed to export heightmap" << std::endl;
        return 1;
    }

    // 演示不同种子生成不同地形
    HeightmapGenerator generator2(1024, 1024, 12345);
    generator2.Generate();
    generator2.ExportPNG("heightmap_seed2.png");
    std::cout << "Second heightmap saved to heightmap_seed2.png" << std::endl;

    return 0;
}
