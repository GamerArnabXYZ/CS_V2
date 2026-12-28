#ifndef CRAFTSPRINT_WORLD_CHUNK_GENERATOR_HPP
#define CRAFTSPRINT_WORLD_CHUNK_GENERATOR_HPP

#include "Chunk.hpp"
#include "TerrainGenerator.hpp"
#include <cstdint>

enum class BiomeType : std::uint8_t {
    PLAINS = 0,
    FOREST = 1,
    DESERT = 2,
    SNOWY = 3,
    STONY = 4,
    JUNGLE = 5,
    TAIGA = 6,
    SAVANNA = 7,
    SWAMP = 8
};

// Converts deterministic height samples into reusable block IDs inside one chunk.
class ChunkGenerator {
public:
    ChunkGenerator(std::uint32_t seed, std::int32_t baseHeight = 8,
                   std::int32_t amplitude = 5, std::int32_t featureScale = 32,
                   std::int32_t dirtDepth = 3);

    // Rebuilds every cell, including AIR, so recycled chunks cannot retain stale blocks.
    void generate(ChunkData& chunk) const;

    std::int32_t surfaceHeightAt(std::int32_t worldX,
                                 std::int32_t worldZ) const;
    BiomeType biomeAt(std::int32_t worldX, std::int32_t worldZ) const;

private:
    std::uint32_t worldSeed;
    TerrainGenerator terrain;
    std::int32_t surfaceDirtDepth;
};

#endif
