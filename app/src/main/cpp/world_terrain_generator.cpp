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
              FastNoiseLite::FractalType_FBm, 3, 0.0028f, 0.48f)),
          region(makeNoise(seed, 0x5245474eU,
              FastNoiseLite::NoiseType_OpenSimplex2,
              FastNoiseLite::FractalType_FBm, 3, 0.0065f, 0.5f)),
          hills(makeNoise(seed, 0x48494c4cU,
              FastNoiseLite::NoiseType_OpenSimplex2,
              FastNoiseLite::FractalType_FBm, 4, 0.012f, 0.5f)),
          ridges(makeNoise(seed, 0x52494447U,
              FastNoiseLite::NoiseType_Perlin,
              FastNoiseLite::FractalType_Ridged, 4, 0.010f, 0.52f)),
          valleys(makeNoise(seed, 0x56414c4cU,
              FastNoiseLite::NoiseType_OpenSimplex2S,
              FastNoiseLite::FractalType_FBm, 3, 0.008f, 0.5f)),
          detail(makeNoise(seed, 0x4445544cU,
              FastNoiseLite::NoiseType_Perlin,
              FastNoiseLite::FractalType_FBm, 3, 0.035f, 0.5f)) {}

    FastNoiseLite continental;
    FastNoiseLite region;
    FastNoiseLite hills;
    FastNoiseLite ridges;
    FastNoiseLite valleys;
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
    // The frequency bands are tuned for the current ~200 m playable footprint:
    // broad continentalness shapes lowlands, region noise selects uplands, and
    // higher-frequency fields sculpt rolling hills, mountain ridges and valleys.
    const float continentalness = noise_->continental.GetNoise(worldX, worldZ);
    const float landMask = smoothStep(-0.28f, 0.28f, continentalness);
    const float region = noise_->region.GetNoise(worldX, worldZ);
    const float mountainMask = smoothStep(0.02f, 0.52f, region) * landMask;
    const float hillMask = smoothStep(-0.35f, 0.32f, region) *
                           landMask * (1.0f - 0.72f * mountainMask);

    const float rollingHills = noise_->hills.GetNoise(worldX, worldZ);
    const float ridgeNoise = std::max(0.0f, noise_->ridges.GetNoise(worldX, worldZ));
    const float valleyNoise = noise_->valleys.GetNoise(worldX, worldZ);
    const float fineDetail = noise_->detail.GetNoise(worldX, worldZ);

    const double lowlandBase = -9.0 + static_cast<double>(landMask) * 17.0;
    const double hillRelief = static_cast<double>(rollingHills) *
                              (1.8 + 8.5 * hillMask);
    const double ridgeShape = static_cast<double>(ridgeNoise);
    const double mountainRelief = ridgeShape * ridgeShape * 52.0 * mountainMask;
    const double valleyCarve = std::pow(
        static_cast<double>(std::max(0.0f, valleyNoise)), 3.0) *
        10.0 * mountainMask;
    const double localDetail = static_cast<double>(fineDetail) *
                               (0.35 + 0.45 * landMask);
    return lowlandBase + hillRelief + mountainRelief - valleyCarve + localDetail;
}
