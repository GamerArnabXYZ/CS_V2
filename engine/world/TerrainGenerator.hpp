#ifndef CRAFTSPRINT_WORLD_TERRAIN_GENERATOR_HPP
#define CRAFTSPRINT_WORLD_TERRAIN_GENERATOR_HPP

#include "WorldSeed.hpp"
#include <cstdint>

// Deterministic integer-only, domain-warped multi-scale terrain noise.
class TerrainGenerator {
public:
    TerrainGenerator(std::uint32_t seed, std::int32_t baseHeight,
                     std::int32_t amplitude, std::int32_t featureScale);

    std::int32_t heightAt(std::int32_t worldX, std::int32_t worldZ) const;

private:
    std::uint32_t worldSeed;
    std::int32_t base;
    std::int32_t heightAmplitude;
    std::int32_t scale;

    static std::uint32_t smoothQ16(std::uint32_t value);
    static std::uint32_t lerpQ16(std::uint32_t a, std::uint32_t b,
                                 std::uint32_t amount);
    std::uint32_t latticeValue(std::int32_t gridX, std::int32_t gridZ,
                               std::uint32_t salt) const;
    std::uint32_t noiseAt(std::int32_t worldX, std::int32_t worldZ,
                          std::int32_t cellScale, std::uint32_t salt) const;
};

#endif
