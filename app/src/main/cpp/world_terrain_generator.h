#pragma once

#include <cstdint>
#include <memory>

// Seeded natural-landform height sampler using absolute world coordinates.
//
// The same seed and absolute world coordinates always address the same
// mathematical terrain field, independent of chunk generation order.
// This is the shared height source for the runtime landscape mesh, ground
// queries and collision samples. Chunk streaming remains a separate system.
class WorldTerrainGenerator {
public:
    // Increment when generation parameters or sampling rules change; this identifies
    // the terrain algorithm for diagnostics and reproducibility.
    static constexpr std::uint32_t kGeneratorVersion = 2;

    explicit WorldTerrainGenerator(std::uint64_t worldSeed);
    ~WorldTerrainGenerator();

    WorldTerrainGenerator(const WorldTerrainGenerator&) = delete;
    WorldTerrainGenerator& operator=(const WorldTerrainGenerator&) = delete;
    WorldTerrainGenerator(WorldTerrainGenerator&&) noexcept;
    WorldTerrainGenerator& operator=(WorldTerrainGenerator&&) noexcept;

    // Returns terrain elevation in metres for an absolute world-space X/Z.
    // Returns NaN for non-finite coordinates.
    double sampleHeight(double worldX, double worldZ) const;

    std::uint64_t seed() const noexcept { return worldSeed_; }

private:
    class NoiseSet;
    std::uint64_t worldSeed_;
    std::unique_ptr<NoiseSet> noise_;
};
