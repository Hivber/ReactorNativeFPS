#include "world_terrain_generator.h"

#include "third_party/fastnoise/FastNoiseLite.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

namespace {
std::uint32_t mixSeed(std::uint64_t seed, std::uint32_t salt) {
    std::uint64_t value = seed + 0x9e3779b97f4a7c15ULL + salt;
    value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
    value ^= value >> 31U;
    return static_cast<std::uint32_t>(value ^ (value >> 32U));
}

float smoothStep(float edge0, float edge1, float value) {
    const float t = std::max(0.0f, std::min(1.0f,
        (value - edge0) / (edge1 - edge0)));
    return t * t * (3.0f - 2.0f * t);
}

FastNoiseLite makeNoise(std::uint64_t seed, std::uint32_t salt,
                        FastNoiseLite::NoiseType type,
                        FastNoiseLite::FractalType fractal,
                        int octaves, float frequency, float gain) {
    FastNoiseLite noise(static_cast<int>(mixSeed(seed, salt) & 0x7fffffffU));
    noise.SetNoiseType(type);
    noise.SetFractalType(fractal);
    noise.SetFractalOctaves(octaves);
    noise.SetFractalGain(gain);
    noise.SetFrequency(frequency);
    return noise;
}
} // namespace

class WorldTerrainGenerator::NoiseSet {
public:
    explicit NoiseSet(std::uint64_t seed)
        : continental(makeNoise(seed, 0x434f4e54U,
              FastNoiseLite::NoiseType_OpenSimplex2S,
              FastNoiseLite::FractalType_FBm, 4, 0.00022f, 0.48f)),
          hills(makeNoise(seed, 0x48494c4cU,
              FastNoiseLite::NoiseType_OpenSimplex2,
              FastNoiseLite::FractalType_FBm, 5, 0.0017f, 0.5f)),
          ridges(makeNoise(seed, 0x52494447U,
              FastNoiseLite::NoiseType_Perlin,
              FastNoiseLite::FractalType_Ridged, 4, 0.00085f, 0.52f)),
          detail(makeNoise(seed, 0x4445544cU,
              FastNoiseLite::NoiseType_Perlin,
              FastNoiseLite::FractalType_FBm, 3, 0.018f, 0.5f)) {}

    FastNoiseLite continental;
    FastNoiseLite hills;
    FastNoiseLite ridges;
    FastNoiseLite detail;
};

WorldTerrainGenerator::WorldTerrainGenerator(std::uint64_t worldSeed)
    : worldSeed_(worldSeed), noise_(std::make_unique<NoiseSet>(worldSeed)) {}

WorldTerrainGenerator::~WorldTerrainGenerator() = default;
WorldTerrainGenerator::WorldTerrainGenerator(WorldTerrainGenerator&&) noexcept = default;
WorldTerrainGenerator& WorldTerrainGenerator::operator=(WorldTerrainGenerator&&) noexcept = default;

double WorldTerrainGenerator::sampleHeight(double worldX, double worldZ) const {
    if (!std::isfinite(worldX) || !std::isfinite(worldZ))
        return std::numeric_limits<double>::quiet_NaN();

    // All layers sample absolute world coordinates. Adjacent chunks therefore
    // share identical edge values even when generated in different orders.
    const float continentalness = noise_->continental.GetNoise(worldX, worldZ);
    const float landMask = smoothStep(-0.22f, 0.20f, continentalness);
    const float mountainMask = smoothStep(0.08f, 0.58f, continentalness);

    const float rollingHills = noise_->hills.GetNoise(worldX, worldZ);
    const float ridgeNoise = std::max(0.0f, noise_->ridges.GetNoise(worldX, worldZ));
    const float fineDetail = noise_->detail.GetNoise(worldX, worldZ);

    const double oceanAndLowland = -22.0 + static_cast<double>(landMask) * 47.0;
    const double hillsHeight = static_cast<double>(rollingHills) *
                               (2.5 + 5.0 * landMask);
    const double mountainHeight = static_cast<double>(ridgeNoise * ridgeNoise) *
                                  64.0 * mountainMask;
    const double detailHeight = static_cast<double>(fineDetail) *
                                0.65 * landMask;
    return oceanAndLowland + hillsHeight + mountainHeight + detailHeight;
}
