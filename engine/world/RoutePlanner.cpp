#include "RoutePlanner.hpp"
#include "WorldSeed.hpp"
#include <limits>

namespace {
RouteDirection turnLeft(RouteDirection direction) {
    return static_cast<RouteDirection>(
        (static_cast<unsigned>(direction) + 3u) & 3u);
}

RouteDirection turnRight(RouteDirection direction) {
    return static_cast<RouteDirection>(
        (static_cast<unsigned>(direction) + 1u) & 3u);
}

void advance(RouteDirection direction, std::int32_t distance,
             std::int32_t* x, std::int32_t* z) {
    switch (direction) {
        case RouteDirection::NORTH: *z += distance; break;
        case RouteDirection::EAST:  *x += distance; break;
        case RouteDirection::SOUTH: *z -= distance; break;
        case RouteDirection::WEST:  *x -= distance; break;
    }
}
}

RoutePlanner::RoutePlanner(std::uint32_t seed, std::int32_t baseHeight,
                           std::int32_t amplitude, std::int32_t featureScale)
    : routeSeed(seed ^ 0x6a09e667u),
      terrain(seed, baseHeight, amplitude, featureScale) {}

std::int32_t RoutePlanner::surfaceHeightAt(std::int32_t worldX,
                                           std::int32_t worldZ) const {
    return terrain.heightAt(worldX, worldZ);
}

bool RoutePlanner::segmentAt(std::uint32_t index, RouteSegment* output) const {
    if (!output) return false;

    // Each segment advances 24 blocks; reject indices whose cumulative
    // displacement could overflow signed world coordinates.
    const std::uint64_t distance =
        static_cast<std::uint64_t>(index) * SEGMENT_LENGTH;
    // Keep random-access queries bounded; one million segments already spans
    // 24 million world blocks while avoiding pathological generation loops.
    if (index > 1000000u || distance > static_cast<std::uint64_t>(
            std::numeric_limits<std::int32_t>::max() / 2)) return false;

    std::int32_t x = 0;
    std::int32_t z = 0;
    RouteDirection direction = RouteDirection::NORTH;
    RouteSegment result;

    for (std::uint32_t i = 0; i <= index; ++i) {
        result.index = i;
        result.direction = direction;
        result.startX = x;
        result.startZ = z;
        result.minSurfaceY = std::numeric_limits<std::int32_t>::max();
        result.maxSurfaceY = std::numeric_limits<std::int32_t>::min();
        result.maximumSurfaceStep = 0;
        for (std::int32_t sample = 0; sample <= SEGMENT_LENGTH; ++sample) {
            std::int32_t sampleX = result.startX;
            std::int32_t sampleZ = result.startZ;
            advance(direction, sample, &sampleX, &sampleZ);
            const std::int32_t height = terrain.heightAt(sampleX, sampleZ);
            result.surfaceSamples[sample] = height;
            if (height < result.minSurfaceY) result.minSurfaceY = height;
            if (height > result.maxSurfaceY) result.maxSurfaceY = height;
            if (sample > 0) {
                const std::int64_t delta = static_cast<std::int64_t>(height) -
                    result.surfaceSamples[sample - 1];
                const std::uint32_t step = static_cast<std::uint32_t>(
                    delta < 0 ? -delta : delta);
                if (step > result.maximumSurfaceStep)
                    result.maximumSurfaceStep = step;
            }
        }
        result.startSurfaceY = result.surfaceSamples[0];
        advance(direction, SEGMENT_LENGTH, &x, &z);
        result.endX = x;
        result.endZ = z;
        result.endSurfaceY = result.surfaceSamples[SEGMENT_LENGTH];

        // A seeded turn decision at the segment boundary keeps the route
        // continuous and makes every segment independently reproducible.
        const std::uint32_t turnHash = worldHash(
            routeSeed, static_cast<std::int32_t>(i), 0, 0);
        const bool turns = (turnHash % 5u) == 0u;
        if (!turns) {
            result.kind = RouteSegmentKind::STRAIGHT;
        } else if ((turnHash & 0x100u) == 0u) {
            result.kind = RouteSegmentKind::TURN_LEFT;
            direction = turnLeft(direction);
        } else {
            result.kind = RouteSegmentKind::TURN_RIGHT;
            direction = turnRight(direction);
        }
    }

    *output = result;
    return true;
}
