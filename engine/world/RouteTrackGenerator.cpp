#include "RouteTrackGenerator.hpp"
#include "ChunkCoordinates.hpp"
#include <limits>

namespace {
bool setWorldCell(ChunkData& chunk, std::int32_t worldX, std::int32_t worldY,
                  std::int32_t worldZ, BlockType block) {
    const ChunkCoord target = worldToChunkCoord(worldX, worldY, worldZ);
    if (target != chunk.position()) return false;
    const LocalBlockCoord local = worldToLocalCoord(worldX, worldY, worldZ);
    return chunk.set(local.x, local.y, local.z, static_cast<BlockId>(block));
}

bool validDirection(RouteDirection direction) {
    return static_cast<unsigned>(direction) <=
        static_cast<unsigned>(RouteDirection::WEST);
}
}

RouteTrackGenerator::RouteTrackGenerator(std::uint32_t seed,
                                         std::int32_t baseHeight,
                                         std::int32_t amplitude,
                                         std::int32_t featureScale)
    : route(seed, baseHeight, amplitude, featureScale) {}

bool RouteTrackGenerator::generateSegment(ChunkData& chunk,
                                          const RouteSegment& segment) const {
    if (!validDirection(segment.direction)) return false;

    std::int32_t stepX = 0;
    std::int32_t stepZ = 0;
    std::int32_t sideX = 0;
    std::int32_t sideZ = 0;
    switch (segment.direction) {
        case RouteDirection::NORTH:
            stepZ = 1;
            sideX = 1;
            break;
        case RouteDirection::EAST:
            stepX = 1;
            sideZ = 1;
            break;
        case RouteDirection::SOUTH:
            stepZ = -1;
            sideX = 1;
            break;
        case RouteDirection::WEST:
            stepX = -1;
            sideZ = 1;
            break;
    }

    const std::int64_t expectedEndX =
        static_cast<std::int64_t>(segment.startX) +
        static_cast<std::int64_t>(stepX) * RoutePlanner::SEGMENT_LENGTH;
    const std::int64_t expectedEndZ =
        static_cast<std::int64_t>(segment.startZ) +
        static_cast<std::int64_t>(stepZ) * RoutePlanner::SEGMENT_LENGTH;
    if (expectedEndX != segment.endX || expectedEndZ != segment.endZ)
        return false;

    const std::int64_t minCoordinate = std::numeric_limits<std::int32_t>::min();
    const std::int64_t maxCoordinate = std::numeric_limits<std::int32_t>::max();
    for (std::int32_t distance = 0;
         distance <= RoutePlanner::SEGMENT_LENGTH; ++distance) {
        const std::int64_t centerX =
            static_cast<std::int64_t>(segment.startX) +
            static_cast<std::int64_t>(stepX) * distance;
        const std::int64_t centerZ =
            static_cast<std::int64_t>(segment.startZ) +
            static_cast<std::int64_t>(stepZ) * distance;

        for (std::int32_t lane = -TRACK_WIDTH / 2;
             lane <= TRACK_WIDTH / 2; ++lane) {
            const std::int64_t worldX = centerX +
                static_cast<std::int64_t>(sideX) * lane;
            const std::int64_t worldZ = centerZ +
                static_cast<std::int64_t>(sideZ) * lane;
            if (worldX < minCoordinate || worldX > maxCoordinate ||
                worldZ < minCoordinate || worldZ > maxCoordinate)
                return false;

            const std::int32_t x = static_cast<std::int32_t>(worldX);
            const std::int32_t z = static_cast<std::int32_t>(worldZ);
            const std::int32_t deckY = route.surfaceHeightAt(x, z) + 1;
            setWorldCell(chunk, x, deckY, z, BlockType::TRACK_DECK);
            for (std::int32_t head = 1; head <= RUNNER_HEADROOM; ++head) {
                if (static_cast<std::int64_t>(deckY) + head > maxCoordinate)
                    return false;
                setWorldCell(chunk, x, deckY + head, z, BlockType::AIR);
            }
        }
    }
    return true;
}
