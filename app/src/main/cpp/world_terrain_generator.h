#pragma once

#include <cstdint>
#include <memory>

// Global-coordinate procedural terrain sampler.
//
// The same seed and absolute world coordinates always address the same
// mathematical terrain field, independent of chunk generation order.
// This is the seam-free height source for the future streamed chunk system;
// it does not allocate chunks or replace the current renderer by itself.
class WorldTerrainGenerator {
public:
    // Increment when generation parameters or sampling rules change; saves
    // must retain this value so old worlds are never silently regenerated.
    static constexpr std::uint32_t kGeneratorVersion = 1;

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
