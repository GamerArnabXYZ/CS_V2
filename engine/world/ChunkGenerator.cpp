#include "ChunkGenerator.hpp"
#include "ChunkCoordinates.hpp"
#include <limits>

namespace {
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
                    type = BlockType::GRASS;
                } else if (worldY < surfaceY) {
                    const std::int64_t depth =
                        static_cast<std::int64_t>(surfaceY) - worldY;
                    type = depth <= surfaceDirtDepth
                        ? BlockType::DIRT : BlockType::STONE;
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

            // Keep species selection in world space so every chunk generates
            // the same tree, including trees whose canopy crosses chunk edges.
            // Guarantee a nearby birch grove around the default World Lab spawn
            // (8, 8), then keep birch common throughout the wider generated world.
            const bool spawnGrove = (gridX == 0 && gridZ == 2);
            const bool birch = spawnGrove || ((hash >> 22u) % 3u) == 0u;
            const BlockType logType = birch ? BlockType::BIRCH_LOG : BlockType::OAK_LOG;
            const BlockType leavesType = birch ? BlockType::BIRCH_LEAVES : BlockType::OAK_LEAVES;
            const int trunkHeight = (birch ? 4 : 3) +
                static_cast<int>((hash >> 14u) % 3u);
            const std::int64_t crownY = static_cast<std::int64_t>(surface) + trunkHeight;

            for (int y = 1; y <= trunkHeight; ++y) {
                setChunkBlockIfAir(chunk, rootX, static_cast<std::int64_t>(surface) + y,
                                   rootZ, logType);
            }

            // Birch crowns are slightly narrower; both shapes remain block-based.
            for (int dy = -1; dy <= 2; ++dy) {
                const int radius = birch
                    ? (dy == 2 ? 0 : (dy == 1 ? 1 : 1))
                    : (dy == 2 ? 0 : (dy == 1 ? 1 : 2));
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
