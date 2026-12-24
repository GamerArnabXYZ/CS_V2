#include "ChunkGenerator.hpp"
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
}

ChunkGenerator::ChunkGenerator(std::uint32_t seed, std::int32_t baseHeight,
                               std::int32_t amplitude, std::int32_t featureScale,
                               std::int32_t dirtDepth)
    : terrain(seed, baseHeight, amplitude, featureScale),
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
}
