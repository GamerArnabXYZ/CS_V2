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

std::int32_t safeScale(std::int32_t value, std::int32_t multiplier) {
    const std::int64_t result = static_cast<std::int64_t>(value) * multiplier;
    if (result > std::numeric_limits<std::int32_t>::max())
        return std::numeric_limits<std::int32_t>::max();
    return result < 1 ? 1 : static_cast<std::int32_t>(result);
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
                                             std::int32_t gridZ,
                                             std::uint32_t salt) const {
    return worldHash(worldSeed ^ salt, gridX, 0, gridZ) & 0xffffu;
}

std::uint32_t TerrainGenerator::noiseAt(std::int32_t worldX,
                                        std::int32_t worldZ,
                                        std::int32_t cellScale,
                                        std::uint32_t salt) const {
    const std::int32_t safeCellScale = cellScale < 1 ? 1 : cellScale;
    const std::int32_t gridX = floorDivWorld(worldX, safeCellScale);
    const std::int32_t gridZ = floorDivWorld(worldZ, safeCellScale);
    const std::uint32_t fractionX = static_cast<std::uint32_t>(
        (static_cast<std::int64_t>(floorModWorld(worldX, safeCellScale)) * Q16_ONE) /
        safeCellScale);
    const std::uint32_t fractionZ = static_cast<std::uint32_t>(
        (static_cast<std::int64_t>(floorModWorld(worldZ, safeCellScale)) * Q16_ONE) /
        safeCellScale);

    const std::uint32_t tx = smoothQ16(fractionX);
    const std::uint32_t tz = smoothQ16(fractionZ);
    const std::int32_t nextX = gridX == std::numeric_limits<std::int32_t>::max()
        ? gridX : gridX + 1;
    const std::int32_t nextZ = gridZ == std::numeric_limits<std::int32_t>::max()
        ? gridZ : gridZ + 1;
    const std::uint32_t north = lerpQ16(
        latticeValue(gridX, gridZ, salt),
        latticeValue(nextX, gridZ, salt), tx);
    const std::uint32_t south = lerpQ16(
        latticeValue(gridX, nextZ, salt),
        latticeValue(nextX, nextZ, salt), tx);
    return lerpQ16(north, south, tz);
}

std::int32_t TerrainGenerator::heightAt(std::int32_t worldX,
                                        std::int32_t worldZ) const {
    if (heightAmplitude == 0) return base;

    // Gentle domain warp keeps landforms irregular without making the terrain
    // look like a field of twisted craters.
    const std::int32_t warpScale = safeScale(scale, 12);
    const std::uint32_t warpX = noiseAt(worldX, worldZ, warpScale, 0x68bc21ebu);
    const std::uint32_t warpZ = noiseAt(worldX, worldZ, warpScale, 0x02e5be93u);
    const std::int64_t warpRange = static_cast<std::int64_t>(scale);
    const std::int32_t warpedX = clampToInt32(
        static_cast<std::int64_t>(worldX) +
        ((static_cast<std::int64_t>(warpX) - 32768) * warpRange) / 32768);
    const std::int32_t warpedZ = clampToInt32(
        static_cast<std::int64_t>(worldZ) +
        ((static_cast<std::int64_t>(warpZ) - 32768) * warpRange) / 32768);

    // Broad rolling landforms dominate; smaller octaves add block-scale
    // variation without turning every region into dense, alien-looking bumps.
    const std::uint32_t broad = noiseAt(
        warpedX, warpedZ, safeScale(scale, 6), 0x9e3779b9u);
    const std::uint32_t middle = noiseAt(
        warpedX, warpedZ, safeScale(scale, 3), 0x85ebca6bu);
    const std::uint32_t fine = noiseAt(
        warpedX, warpedZ, safeScale(scale, 3) / 2, 0xc2b2ae35u);
    const std::uint32_t detail = noiseAt(
        warpedX, warpedZ, safeScale(scale, 3) / 4, 0x27d4eb2fu);
    const std::uint32_t combined = static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(broad) * 8u +
         static_cast<std::uint64_t>(middle) * 4u +
         static_cast<std::uint64_t>(fine) * 2u + detail) / 15u);

    // Continentalness chooses broad landform families rather than making
    // every location behave like the same random hill field.
    const std::uint32_t continent = noiseAt(
        warpedX, warpedZ, safeScale(scale, 28), 0x165667b1u);
    const std::int64_t continentDelta = static_cast<std::int64_t>(continent) - 32768;
    const std::uint32_t distanceFromMid = static_cast<std::uint32_t>(
        continentDelta < 0 ? -continentDelta : continentDelta);

    // Wide, low-relief plains sit around the middle continental band.
    const std::uint32_t plainMask = 65535u - smoothQ16(
        static_cast<std::uint32_t>((static_cast<std::uint64_t>(distanceFromMid) * 65535u) /
                                   32768u));
    const std::uint32_t reliefQ16 = 18000u +
        static_cast<std::uint32_t>((static_cast<std::uint64_t>(65535u - plainMask) * 48000u) /
                                   65535u);

    const std::int64_t signedNoise = static_cast<std::int64_t>(combined) * 2 - 65535;
    std::int64_t signedOffset =
        (signedNoise * heightAmplitude * reliefQ16) /
        (65535ll * 65536ll);

    // Mountain belts use long, warped ridgelines instead of isolated radial peaks.
    const std::uint32_t mountainMask = smoothQ16(
        continent <= 34000u ? 0u :
        (continent >= 41000u ? 65535u :
         static_cast<std::uint32_t>((static_cast<std::uint64_t>(continent - 34000u) * 65535u) /
                                    7000u)));
    const std::uint32_t ridgeNoise = noiseAt(
        warpedX, warpedZ, safeScale(scale, 9), 0x3c6ef372u);
    const std::uint32_t ridgeDistance = ridgeNoise > 32768u
        ? ridgeNoise - 32768u : 32768u - ridgeNoise;
    const std::uint32_t ridgeStrength = ridgeDistance >= 32767u
        ? 0u
        : 65535u - static_cast<std::uint32_t>(
            static_cast<std::uint64_t>(ridgeDistance) * 2u);
    // Keep a modest foothill envelope, but concentrate most elevation near
    // the ridge crest. Squaring the normalized ridge signal narrows the high
    // spine and leaves lower shoulders/valleys between neighbouring crests.
    const std::uint32_t ridgeStrengthSquared = static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(ridgeStrength) * ridgeStrength) / 65535u);
    const std::uint32_t mountainRelief = 9000u +
        static_cast<std::uint32_t>((static_cast<std::uint64_t>(ridgeStrength) * 14000u) / 65535u) +
        static_cast<std::uint32_t>((static_cast<std::uint64_t>(ridgeStrengthSquared) * 44000u) / 65535u);
    const std::int64_t mountainLift =
        (static_cast<std::int64_t>(mountainRelief) * heightAmplitude * mountainMask) /
        (65535ll * 65535ll);
    signedOffset += mountainLift;

    // Ravines follow warped noise contours, producing winding cuts rather than
    // circular pits. A broad shoulder blends into a narrower, deeper channel,
    // giving the cut a valley floor and readable banks without another noise sample.
    const std::uint32_t ravineNoise = noiseAt(
        warpedX, warpedZ, safeScale(scale, 8), 0xa54ff53au);
    const std::uint32_t ravineDistance = ravineNoise > 32768u
        ? ravineNoise - 32768u : 32768u - ravineNoise;
    const std::uint32_t ravineShoulderMask = 65535u - smoothQ16(
        ravineDistance <= 500u ? 0u :
        (ravineDistance >= 6000u ? 65535u :
         static_cast<std::uint32_t>((static_cast<std::uint64_t>(ravineDistance - 500u) * 65535u) /
                                    5500u)));
    const std::uint32_t ravineChannelMask = 65535u - smoothQ16(
        ravineDistance <= 250u ? 0u :
        (ravineDistance >= 1800u ? 65535u :
         static_cast<std::uint32_t>((static_cast<std::uint64_t>(ravineDistance - 250u) * 65535u) /
                                    1550u)));
    const std::uint64_t ravineStrength =
        static_cast<std::uint64_t>(ravineShoulderMask) * 16000u +
        static_cast<std::uint64_t>(ravineChannelMask) * 26000u;
    const std::int64_t ravineDepth =
        (static_cast<std::int64_t>(heightAmplitude) *
         static_cast<std::int64_t>(ravineStrength)) /
        (65535ll * 65535ll);
    signedOffset -= ravineDepth;

    if (signedOffset > heightAmplitude) signedOffset = heightAmplitude;
    if (signedOffset < -static_cast<std::int64_t>(heightAmplitude))
        signedOffset = -static_cast<std::int64_t>(heightAmplitude);
    return clampToInt32(static_cast<std::int64_t>(base) + signedOffset);
}
