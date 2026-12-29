#include "ChunkGenerator.hpp"
#include "ChunkCoordinates.hpp"
#include <limits>

namespace {
const std::int32_t BIOME_REGION_SIZE = 256;

struct BiomeSite {
    std::int32_t x;
    std::int32_t z;
    BiomeType type;
};

BiomeType biomeFromHash(std::uint32_t hash) {
    const std::uint32_t roll = hash % 100u;
    if (roll < 30u) return BiomeType::PLAINS;
    if (roll < 54u) return BiomeType::FOREST;
    if (roll < 65u) return BiomeType::DESERT;
    if (roll < 73u) return BiomeType::SNOWY;
    if (roll < 80u) return BiomeType::STONY;
    if (roll < 86u) return BiomeType::JUNGLE;
    if (roll < 92u) return BiomeType::TAIGA;
    if (roll < 97u) return BiomeType::SAVANNA;
    return BiomeType::SWAMP;
}

std::int32_t clampWorldCoordinate(std::int64_t value) {
    if (value > std::numeric_limits<std::int32_t>::max())
        return std::numeric_limits<std::int32_t>::max();
    if (value < std::numeric_limits<std::int32_t>::min())
        return std::numeric_limits<std::int32_t>::min();
    return static_cast<std::int32_t>(value);
}

std::int32_t worldBlockCoordinate(std::int32_t chunkCoordinate,
                                  int localCoordinate, int chunkSize) {
    return clampWorldCoordinate(
        static_cast<std::int64_t>(chunkCoordinate) * chunkSize + localCoordinate);
}


BlockType undergroundBlock(std::uint32_t seed, std::int32_t worldX,
                             std::int32_t worldY, std::int32_t worldZ,
                             std::int64_t depth) {
    // Broad 4x4x4 geological patches keep rock variants coherent across chunks.
    const std::int32_t rockX = floorDivWorld(worldX, 4);
    const std::int32_t rockY = floorDivWorld(worldY, 4);
    const std::int32_t rockZ = floorDivWorld(worldZ, 4);
    const std::uint32_t rockHash = worldHash(seed ^ 0x6d2b79f5u, rockX, rockY, rockZ);
    const std::uint32_t rockRoll = rockHash % 1000u;

    BlockType base = BlockType::STONE;
    if (depth > 32) {
        base = BlockType::DEEPSLATE;
    } else if (rockRoll < 70u) {
        base = BlockType::GRANITE;
    } else if (rockRoll < 125u) {
        base = BlockType::ANDESITE;
    } else if (rockRoll < 170u) {
        base = BlockType::DIORITE;
    } else if (rockRoll < 195u) {
        base = BlockType::TUFF;
    } else if (rockRoll < 205u) {
        base = BlockType::CALCITE;
    }

    // Small 2x2x2 ore pockets are deterministic in world space, not chunk space.
    const std::int32_t oreX = floorDivWorld(worldX, 2);
    const std::int32_t oreY = floorDivWorld(worldY, 2);
    const std::int32_t oreZ = floorDivWorld(worldZ, 2);
    const std::uint32_t oreHash = worldHash(seed ^ 0xb5297a4du, oreX, oreY, oreZ);
    const std::uint32_t oreRoll = oreHash % 10000u;
    if (depth >= 24 && depth <= 56 && oreRoll < 4u) return BlockType::DIAMOND_ORE;
    if (depth >= 16 && depth <= 56 && oreRoll < 18u) return BlockType::GOLD_ORE;
    if (depth >= 8 && depth <= 56 && oreRoll < 55u) return BlockType::IRON_ORE;
    if (depth >= 5 && depth <= 60 && oreRoll < 150u) return BlockType::COAL_ORE;
    return base;
}


void setChunkBlockIfAir(ChunkData& chunk, std::int64_t worldX,
                        std::int64_t worldY, std::int64_t worldZ,
                        BlockType type) {
    const ChunkCoord& coord = chunk.position();
    const std::int64_t originX = static_cast<std::int64_t>(coord.x) * ChunkData::WIDTH;
    const std::int64_t originY = static_cast<std::int64_t>(coord.y) * ChunkData::HEIGHT;
    const std::int64_t originZ = static_cast<std::int64_t>(coord.z) * ChunkData::DEPTH;
    const std::int64_t localX = worldX - originX;
    const std::int64_t localY = worldY - originY;
    const std::int64_t localZ = worldZ - originZ;
    if (localX < 0 || localX >= ChunkData::WIDTH ||
        localY < 0 || localY >= ChunkData::HEIGHT ||
        localZ < 0 || localZ >= ChunkData::DEPTH) return;
    if (chunk.get(static_cast<int>(localX), static_cast<int>(localY),
                  static_cast<int>(localZ)) != static_cast<BlockId>(BlockType::AIR)) return;
    chunk.set(static_cast<int>(localX), static_cast<int>(localY),
              static_cast<int>(localZ), static_cast<BlockId>(type));
}
}

ChunkGenerator::ChunkGenerator(std::uint32_t seed, std::int32_t baseHeight,
                               std::int32_t amplitude, std::int32_t featureScale,
                               std::int32_t dirtDepth)
    : worldSeed(seed), terrain(seed, baseHeight, amplitude, featureScale),
      surfaceDirtDepth(dirtDepth < 0 ? 0 : dirtDepth) {}

std::int32_t ChunkGenerator::surfaceHeightAt(std::int32_t worldX,
                                             std::int32_t worldZ) const {
    return terrain.heightAt(worldX, worldZ);
}

BiomeType ChunkGenerator::biomeAt(std::int32_t worldX,
                                     std::int32_t worldZ) const {
    const std::int32_t cellX = floorDivWorld(worldX, BIOME_REGION_SIZE);
    const std::int32_t cellZ = floorDivWorld(worldZ, BIOME_REGION_SIZE);
    std::uint64_t bestDistance = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t secondDistance = std::numeric_limits<std::uint64_t>::max();
    BiomeType selected = BiomeType::PLAINS;
    BiomeType second = BiomeType::PLAINS;

    // Larger jittered regions create broad biome belts. Keep the nearest two
    // sites so their material families can blend across a finite boundary band.
    for (std::int32_t dz = -1; dz <= 1; ++dz) {
        for (std::int32_t dx = -1; dx <= 1; ++dx) {
            const std::int32_t gx = cellX + dx;
            const std::int32_t gz = cellZ + dz;
            const std::uint32_t hash = worldHash(worldSeed ^ 0x9e3779b9u, gx, 0, gz);
            const std::int64_t siteX = static_cast<std::int64_t>(gx) * BIOME_REGION_SIZE +
                40 + static_cast<std::int64_t>((hash >> 8u) % 176u);
            const std::int64_t siteZ = static_cast<std::int64_t>(gz) * BIOME_REGION_SIZE +
                40 + static_cast<std::int64_t>((hash >> 16u) % 176u);
            const std::int64_t deltaX = static_cast<std::int64_t>(worldX) - siteX;
            const std::int64_t deltaZ = static_cast<std::int64_t>(worldZ) - siteZ;
            const std::uint64_t distance = static_cast<std::uint64_t>(
                deltaX * deltaX + deltaZ * deltaZ);
            if (distance < bestDistance) {
                secondDistance = bestDistance;
                second = selected;
                bestDistance = distance;
                selected = biomeFromHash(hash >> 1u);
            } else if (distance < secondDistance) {
                secondDistance = distance;
                second = biomeFromHash(hash >> 1u);
            }
        }
    }

    // Blend biome edges with deterministic 8x8 material patches. At the exact
    // boundary both biomes have equal weight; that weight fades to zero into
    // either region. The old reversed 0..100% ramp swapped the entire biome
    // right at the border, creating a visible hard transition.
    const std::uint64_t distanceGap = secondDistance - bestDistance;
    const std::uint64_t transitionBand =
        static_cast<std::uint64_t>(BIOME_REGION_SIZE) * 24u;
    if (selected != second && distanceGap < transitionBand) {
        const std::uint32_t blendPercent = static_cast<std::uint32_t>(
            ((transitionBand - distanceGap) * 50u) / transitionBand);
        const std::uint32_t patchHash = worldHash(
            worldSeed ^ 0x27d4eb2fu,
            floorDivWorld(worldX, 8), 0, floorDivWorld(worldZ, 8));
        if ((patchHash % 100u) < blendPercent) selected = second;
    }
    return selected;
}

void ChunkGenerator::generate(ChunkData& chunk) const {
    const ChunkCoord& coord = chunk.position();

    for (int z = 0; z < ChunkData::DEPTH; ++z) {
        const std::int32_t worldZ =
            worldBlockCoordinate(coord.z, z, ChunkData::DEPTH);

        for (int x = 0; x < ChunkData::WIDTH; ++x) {
            const std::int32_t worldX =
                worldBlockCoordinate(coord.x, x, ChunkData::WIDTH);
            const std::int32_t surfaceY = terrain.heightAt(worldX, worldZ);

            for (int y = 0; y < ChunkData::HEIGHT; ++y) {
                const std::int32_t worldY =
                    worldBlockCoordinate(coord.y, y, ChunkData::HEIGHT);

                BlockType type = BlockType::AIR;
                if (worldY == surfaceY) {
                    const BiomeType biome = biomeAt(worldX, worldZ);
                    switch (biome) {
                        case BiomeType::DESERT:
                            type = BlockType::SAND;
                            break;
                        case BiomeType::SNOWY:
                            type = BlockType::SNOW;
                            break;
                        case BiomeType::STONY:
                            type = BlockType::GRAVEL;
                            break;
                        case BiomeType::FOREST:
                        case BiomeType::JUNGLE:
                        case BiomeType::SWAMP: {
                            const std::uint32_t surfaceHash =
                                worldHash(worldSeed ^ 0x85ebca6bu, worldX, surfaceY, worldZ);
                            type = (surfaceHash % 100u) < 12u
                                ? BlockType::MOSS_BLOCK : BlockType::GRASS;
                            break;
                        }
                        case BiomeType::TAIGA:
                            type = BlockType::SNOW;
                            break;
                        case BiomeType::SAVANNA:
                            type = (worldHash(worldSeed ^ 0x51ed270bu, worldX, surfaceY, worldZ) % 100u) < 35u
                                ? BlockType::GRAVEL : BlockType::GRASS;
                            break;
                        case BiomeType::PLAINS:
                        default:
                            type = BlockType::GRASS;
                            break;
                    }
                } else if (worldY > surfaceY && worldY <= 8) {
                    // Low natural basins fill to a stable sea level, forming ponds and lakes.
                    type = BlockType::WATER;
                } else if (worldY < surfaceY) {
                    const std::int64_t depth =
                        static_cast<std::int64_t>(surfaceY) - worldY;
                    type = depth <= surfaceDirtDepth
                        ? BlockType::DIRT
                        : undergroundBlock(worldSeed, worldX, worldY, worldZ, depth);
                }

                chunk.set(x, y, z, static_cast<BlockId>(type));
            }
        }
    }

    // Trees are placed from a world-space 8x8 candidate grid. Each chunk scans
    // a two-block halo, so trunks/canopies crossing chunk edges are identical
    // regardless of generation order or which neighbouring chunk is loaded.
    const std::int64_t originX = static_cast<std::int64_t>(coord.x) * ChunkData::WIDTH;
    const std::int64_t originZ = static_cast<std::int64_t>(coord.z) * ChunkData::DEPTH;
    const std::int32_t minGridX = floorDivWorld(clampWorldCoordinate(originX - 2), 8);
    const std::int32_t maxGridX = floorDivWorld(clampWorldCoordinate(originX + ChunkData::WIDTH + 1), 8);
    const std::int32_t minGridZ = floorDivWorld(clampWorldCoordinate(originZ - 2), 8);
    const std::int32_t maxGridZ = floorDivWorld(clampWorldCoordinate(originZ + ChunkData::DEPTH + 1), 8);

    for (std::int32_t gridZ = minGridZ; gridZ <= maxGridZ; ++gridZ) {
        for (std::int32_t gridX = minGridX; gridX <= maxGridX; ++gridX) {
            const std::uint32_t hash = worldHash(worldSeed, gridX, 0, gridZ);
            if (((hash >> 6u) % 100u) >= 34u) continue;

            const std::int64_t rootX = static_cast<std::int64_t>(gridX) * 8 +
                static_cast<std::int64_t>(hash & 7u);
            const std::int64_t rootZ = static_cast<std::int64_t>(gridZ) * 8 +
                static_cast<std::int64_t>((hash >> 3u) & 7u);
            if (rootX < std::numeric_limits<std::int32_t>::min() ||
                rootX > std::numeric_limits<std::int32_t>::max() ||
                rootZ < std::numeric_limits<std::int32_t>::min() ||
                rootZ > std::numeric_limits<std::int32_t>::max()) continue;

            const std::int32_t surface = terrain.heightAt(
                static_cast<std::int32_t>(rootX), static_cast<std::int32_t>(rootZ));

            // Forests are dense, plains are sparse, and cold regions can host
            // occasional conifers represented by the available birch model.
            const BiomeType biome = biomeAt(static_cast<std::int32_t>(rootX),
                                            static_cast<std::int32_t>(rootZ));
            const bool spawnGrove = (gridX == 0 && gridZ == 2);
            const std::uint32_t densityRoll = (hash >> 6u) % 100u;
            const std::uint32_t treeChance = biome == BiomeType::FOREST ? 62u
                : (biome == BiomeType::JUNGLE ? 76u
                : (biome == BiomeType::TAIGA ? 48u
                : (biome == BiomeType::SWAMP ? 42u
                : (biome == BiomeType::SAVANNA ? 28u
                : (biome == BiomeType::PLAINS ? 12u
                : (biome == BiomeType::SNOWY ? 9u : 0u))))));
            if (!spawnGrove && densityRoll >= treeChance) continue;
            const bool birch = spawnGrove || biome == BiomeType::SNOWY ||
                biome == BiomeType::TAIGA || ((hash >> 22u) % 3u) == 0u;
            const BlockType logType = birch ? BlockType::BIRCH_LOG : BlockType::OAK_LOG;
            const BlockType leavesType = birch ? BlockType::BIRCH_LEAVES : BlockType::OAK_LEAVES;
            const int trunkHeight = biome == BiomeType::JUNGLE
                ? 7 + static_cast<int>((hash >> 14u) % 4u)
                : (biome == BiomeType::TAIGA ? 5 + static_cast<int>((hash >> 14u) % 3u)
                : ((birch ? 4 : 3) + static_cast<int>((hash >> 14u) % 3u)));
            const std::int64_t crownY = static_cast<std::int64_t>(surface) + trunkHeight;

            for (int y = 1; y <= trunkHeight; ++y) {
                setChunkBlockIfAir(chunk, rootX, static_cast<std::int64_t>(surface) + y,
                                   rootZ, logType);
            }

            // Birch crowns are slightly narrower; both shapes remain block-based.
            for (int dy = -1; dy <= 2; ++dy) {
                const int radius = biome == BiomeType::JUNGLE
                    ? (dy == 2 ? 1 : 2)
                    : (biome == BiomeType::TAIGA
                        ? (dy == 2 ? 0 : (dy == 1 ? 1 : 2))
                        : (biome == BiomeType::SAVANNA || biome == BiomeType::SWAMP
                            ? (dy == 2 ? 1 : 2)
                            : (birch ? (dy == 2 ? 0 : 1) : (dy == 2 ? 0 : (dy == 1 ? 1 : 2)))));
                for (int dz = -radius; dz <= radius; ++dz) {
                    for (int dx = -radius; dx <= radius; ++dx) {
                        if (dx * dx + dz * dz > radius * radius + 1) continue;
                        setChunkBlockIfAir(chunk, rootX + dx, crownY + dy,
                                           rootZ + dz, leavesType);
                    }
                }
            }
        }
    }
}
