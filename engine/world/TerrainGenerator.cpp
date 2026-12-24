#include "TerrainGenerator.hpp"
#include "ChunkCoordinates.hpp"
#include <limits>

namespace {
const std::uint32_t Q16_ONE = 65536u;

std::int32_t clampToInt32(std::int64_t value) {
    if (value > std::numeric_limits<std::int32_t>::max())
        return std::numeric_limits<std::int32_t>::max();
    if (value < std::numeric_limits<std::int32_t>::min())
        return std::numeric_limits<std::int32_t>::min();
    return static_cast<std::int32_t>(value);
}
}

TerrainGenerator::TerrainGenerator(std::uint32_t seed, std::int32_t baseHeight,
                                   std::int32_t amplitude, std::int32_t featureScale)
    : worldSeed(seed),
      base(baseHeight),
      heightAmplitude(amplitude < 0 ? 0 : amplitude),
      scale(featureScale < 1 ? 1 : featureScale) {}

std::uint32_t TerrainGenerator::smoothQ16(std::uint32_t value) {
    const std::uint64_t t = value;
    const std::uint64_t t2 = (t * t) / Q16_ONE;
    const std::uint64_t smooth = (t2 * (3u * Q16_ONE - 2u * t)) / Q16_ONE;
    return static_cast<std::uint32_t>(smooth);
}

std::uint32_t TerrainGenerator::lerpQ16(std::uint32_t a, std::uint32_t b,
                                        std::uint32_t amount) {
    const std::int64_t delta = static_cast<std::int64_t>(b) - a;
    const std::int64_t result = static_cast<std::int64_t>(a) +
        (delta * static_cast<std::int64_t>(amount)) / Q16_ONE;
    return static_cast<std::uint32_t>(result);
}

std::uint32_t TerrainGenerator::latticeValue(std::int32_t gridX,
                                             std::int32_t gridZ) const {
    return worldHash(worldSeed, gridX, 0, gridZ) & 0xffffu;
}

std::int32_t TerrainGenerator::heightAt(std::int32_t worldX,
                                        std::int32_t worldZ) const {
    if (heightAmplitude == 0) return base;

    const std::int32_t gridX = floorDivWorld(worldX, scale);
    const std::int32_t gridZ = floorDivWorld(worldZ, scale);
    const std::uint32_t fractionX = static_cast<std::uint32_t>(
        (static_cast<std::int64_t>(floorModWorld(worldX, scale)) * Q16_ONE) / scale);
    const std::uint32_t fractionZ = static_cast<std::uint32_t>(
        (static_cast<std::int64_t>(floorModWorld(worldZ, scale)) * Q16_ONE) / scale);

    const std::uint32_t tx = smoothQ16(fractionX);
    const std::uint32_t tz = smoothQ16(fractionZ);
    const std::int32_t nextX = gridX == std::numeric_limits<std::int32_t>::max()
        ? gridX : gridX + 1;
    const std::int32_t nextZ = gridZ == std::numeric_limits<std::int32_t>::max()
        ? gridZ : gridZ + 1;
    const std::uint32_t north = lerpQ16(
        latticeValue(gridX, gridZ), latticeValue(nextX, gridZ), tx);
    const std::uint32_t south = lerpQ16(
        latticeValue(gridX, nextZ), latticeValue(nextX, nextZ), tx);
    const std::uint32_t noise = lerpQ16(north, south, tz);

    const std::int64_t signedOffset =
        (static_cast<std::int64_t>(noise) * 2 * heightAmplitude) / 65535 -
        heightAmplitude;
    return clampToInt32(static_cast<std::int64_t>(base) + signedOffset);
}
