#include "world_terrain_generator.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <algorithm>
#include <limits>

namespace {
bool require(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
}

int main() {
    bool ok = true;
    WorldTerrainGenerator worldA(0x123456789abcdef0ULL);
    WorldTerrainGenerator worldARepeat(0x123456789abcdef0ULL);
    WorldTerrainGenerator worldB(0xfedcba9876543210ULL);

    const double samples[][2] = {
        {-1000.0, -750.0}, {-200.25, 91.5}, {-0.5, -0.5},
        {0.0, 0.0}, {123.25, -87.5}, {999.75, 1200.125}
    };

    bool differentSeedObserved = false;
    for (const auto& point : samples) {
        const double ax = worldA.sampleHeight(point[0], point[1]);
        const double repeated = worldARepeat.sampleHeight(point[0], point[1]);
        const double otherSeed = worldB.sampleHeight(point[0], point[1]);
        ok &= require(std::isfinite(ax), "finite coordinates must produce finite heights");
        ok &= require(ax == repeated, "same seed and coordinates must be bitwise deterministic");
        if (std::isfinite(ax) && std::isfinite(otherSeed) &&
            std::abs(ax - otherSeed) > 1.0e-5) {
            differentSeedObserved = true;
        }
    }
    ok &= require(differentSeedObserved, "different world seeds must alter the terrain field");

    const double nearbyA = worldA.sampleHeight(123.25, -87.5);
    const double nearbyB = worldA.sampleHeight(123.50, -87.5);
    ok &= require(std::isfinite(nearbyA) && std::isfinite(nearbyB),
                  "nearby samples must remain finite");
    ok &= require(std::abs(nearbyA - nearbyB) > 1.0e-8,
                  "nearby world positions must not collapse to one sample");

    // The future chunk sampler will pass shared borders as identical global
    // coordinates. Independent generator instances must therefore agree exactly.
    for (int i = -32; i <= 32; ++i) {
        const double z = static_cast<double>(i) * 3.125;
        const double fromLeftChunk = worldA.sampleHeight(200.0, z);
        const double fromRightChunk = worldARepeat.sampleHeight(200.0, z);
        ok &= require(fromLeftChunk == fromRightChunk,
                      "independent chunks must agree at shared global edge coordinates");
    }

    ok &= require(std::isnan(worldA.sampleHeight(
                      std::numeric_limits<double>::quiet_NaN(), 0.0)),
                  "NaN coordinates must be rejected");
    ok &= require(std::isnan(worldA.sampleHeight(
                      0.0, std::numeric_limits<double>::infinity())),
                  "infinite coordinates must be rejected");

    // The current runtime world spans roughly 200 m. Its height field must
    // contain visible relief at this scale instead of appearing nearly planar.
    double minHeight = std::numeric_limits<double>::infinity();
    double maxHeight = -std::numeric_limits<double>::infinity();
    for (int z = -64; z <= 64; ++z) {
        for (int x = -64; x <= 64; ++x) {
            const double h = worldA.sampleHeight(
                static_cast<double>(x) * (100.0 / 64.0),
                static_cast<double>(z) * (100.0 / 64.0));
            ok &= require(std::isfinite(h), "runtime footprint samples must be finite");
            minHeight = std::min(minHeight, h);
            maxHeight = std::max(maxHeight, h);
        }
    }
    ok &= require(maxHeight - minHeight > 1.0,
                  "200 m runtime footprint must contain measurable natural relief");

    if (!ok) return 1;
    std::cout << "PASS: deterministic terrain sampling, seed separation, local detail, "
                 "shared-edge consistency and invalid-coordinate handling\n";
    return 0;
}
