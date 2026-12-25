#define CGLTF_IMPLEMENTATION
#include "cgltf.h"
#include "glb_geometry_scan.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Expected exactly three retained tree GLB paths.\n";
        return 2;
    }
    const char* names[3] = {"sakura_tree", "quiver_tree", "coconut_palm"};
    for (int i = 0; i < 3; ++i) {
        std::ifstream input(argv[i + 1], std::ios::binary);
        if (!input) {
            std::cerr << "Cannot open tree asset: " << argv[i + 1] << "\n";
            return 3;
        }
        std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(input)),
                                         std::istreambuf_iterator<char>());
        char message[256] = {};
        if (!glbScanModelGeometry(names[i], bytes.data(), bytes.size(), message, sizeof(message))) {
            std::cerr << names[i] << " scan failed: " << message << "\n";
            return 4;
        }
        float x = 0.f, y = 0.f, z = 0.f;
        GLBColliderBox boxes[64];
        const int boxCount = glbGetScannedModelColliderBoxes(names[i], boxes, 64);
        if (!glbGetScannedModelGroundAnchor(names[i], &x, &y, &z) || boxCount <= 0 ||
            !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
            std::cerr << names[i] << " scan produced incomplete geometry metadata.\n";
            return 5;
        }
        std::cout << names[i] << ": " << message << " boxes=" << boxCount << "\n";
    }
    return 0;
}
