#include "RouteTrackGenerator.hpp"
#include "ChunkCoordinates.hpp"
#include <algorithm>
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

bool isTreeBlock(BlockId block) {
    return block == static_cast<BlockId>(BlockType::OAK_LOG) ||
        block == static_cast<BlockId>(BlockType::OAK_LEAVES) ||
        block == static_cast<BlockId>(BlockType::BIRCH_LOG) ||
        block == static_cast<BlockId>(BlockType::BIRCH_LEAVES);
}

void clearTreeColumn(ChunkData& chunk, std::int32_t x, std::int32_t z,
                     std::int32_t deckY, std::int32_t surfaceY) {
    // Remove the complete tree column from the natural ground surface upward.
    // Starting at deckY left trunk sections embedded in the road foundation,
    // which appeared as floating stumps in the World Lab screenshots.
    const std::int64_t firstY = static_cast<std::int64_t>(surfaceY) + 1;
    const std::int64_t lastY = static_cast<std::int64_t>(deckY) + 32;
    for (std::int64_t y = firstY; y <= lastY &&
         y <= std::numeric_limits<std::int32_t>::max(); ++y) {
        const ChunkCoord target = worldToChunkCoord(
            x, static_cast<std::int32_t>(y), z);
        if (target != chunk.position()) continue;
        const LocalBlockCoord local = worldToLocalCoord(
            x, static_cast<std::int32_t>(y), z);
        if (isTreeBlock(chunk.get(local.x, local.y, local.z)))
            chunk.set(local.x, local.y, local.z,
                      static_cast<BlockId>(BlockType::AIR));
    }
}

std::int32_t neighborhoodSurfaceHeight(const RoutePlanner& route,
        const RouteSegment& segment, std::int32_t distance) {
    std::int32_t stepX = 0, stepZ = 0, sideX = 0, sideZ = 0;
    switch (segment.direction) {
        case RouteDirection::NORTH: stepZ = 1; sideX = 1; break;
        case RouteDirection::EAST: stepX = 1; sideZ = 1; break;
        case RouteDirection::SOUTH: stepZ = -1; sideX = 1; break;
        case RouteDirection::WEST: stepX = -1; sideZ = 1; break;
    }
    const std::int64_t cx = static_cast<std::int64_t>(segment.startX) +
        static_cast<std::int64_t>(stepX) * distance;
    const std::int64_t cz = static_cast<std::int64_t>(segment.startZ) +
        static_cast<std::int64_t>(stepZ) * distance;
    std::int32_t highest = std::numeric_limits<std::int32_t>::min();
    for (std::int32_t along = -3; along <= 3; ++along) {
        for (std::int32_t side = -5; side <= 5; ++side) {
            const std::int64_t x = cx + static_cast<std::int64_t>(stepX) * along +
                static_cast<std::int64_t>(sideX) * side;
            const std::int64_t z = cz + static_cast<std::int64_t>(stepZ) * along +
                static_cast<std::int64_t>(sideZ) * side;
            if (x < std::numeric_limits<std::int32_t>::min() ||
                x > std::numeric_limits<std::int32_t>::max() ||
                z < std::numeric_limits<std::int32_t>::min() ||
                z > std::numeric_limits<std::int32_t>::max()) continue;
            highest = std::max(highest, route.surfaceHeightAt(
                static_cast<std::int32_t>(x), static_cast<std::int32_t>(z)));
        }
    }
    return highest;
}

// A route segment uses one constant elevation. The highest nearby terrain
// point across the complete segment and its safety envelope determines the
// deck height, so narrow ravines cannot pull individual road samples down.
std::int32_t segmentDeckHeight(const RoutePlanner& route,
                               const RouteSegment& segment) {
    std::int32_t stepX = 0, stepZ = 0, sideX = 0, sideZ = 0;
    switch (segment.direction) {
        case RouteDirection::NORTH: stepZ = 1; sideX = 1; break;
        case RouteDirection::EAST: stepX = 1; sideZ = 1; break;
        case RouteDirection::SOUTH: stepZ = -1; sideX = 1; break;
        case RouteDirection::WEST: stepX = -1; sideZ = 1; break;
    }
    std::int32_t highest = std::numeric_limits<std::int32_t>::min();
    // Sample the complete segment plus a three-block end buffer in one pass.
    // This is equivalent to the 7x11 local envelope, without repeating the
    // same overlapping neighborhood 25 times.
    for (std::int32_t along = -3;
         along <= RoutePlanner::SEGMENT_LENGTH + 3; ++along) {
        for (std::int32_t side = -5; side <= 5; ++side) {
            const std::int64_t x = static_cast<std::int64_t>(segment.startX) +
                static_cast<std::int64_t>(stepX) * along +
                static_cast<std::int64_t>(sideX) * side;
            const std::int64_t z = static_cast<std::int64_t>(segment.startZ) +
                static_cast<std::int64_t>(stepZ) * along +
                static_cast<std::int64_t>(sideZ) * side;
            if (x < std::numeric_limits<std::int32_t>::min() ||
                x > std::numeric_limits<std::int32_t>::max() ||
                z < std::numeric_limits<std::int32_t>::min() ||
                z > std::numeric_limits<std::int32_t>::max()) continue;
            highest = std::max(highest, route.surfaceHeightAt(
                static_cast<std::int32_t>(x), static_cast<std::int32_t>(z)));
        }
    }
    return highest == std::numeric_limits<std::int32_t>::max()
        ? highest : highest + 1;
}

void placeDeckCell(ChunkData& chunk, const RoutePlanner& route,
                   std::int32_t x, std::int32_t z, std::int32_t deckY) {
    const std::int32_t surfaceY = route.surfaceHeightAt(x, z);
    // Fill the space below elevated lanes so the road is a supported voxel
    // structure rather than a one-block-thick floating ribbon.
    for (std::int64_t y = static_cast<std::int64_t>(surfaceY) + 1;
         y < deckY; ++y) {
        if (y > std::numeric_limits<std::int32_t>::max()) break;
        setWorldCell(chunk, x, static_cast<std::int32_t>(y), z,
                     BlockType::COBBLESTONE);
    }
    setWorldCell(chunk, x, deckY, z, BlockType::TRACK_DECK);
    for (std::int32_t head = 1; head <= 2; ++head) {
        if (static_cast<std::int64_t>(deckY) + head >
            std::numeric_limits<std::int32_t>::max()) break;
        setWorldCell(chunk, x, deckY + head, z, BlockType::AIR);
    }
    clearTreeColumn(chunk, x, z, deckY, surfaceY);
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

        std::int32_t laneX[TRACK_WIDTH];
        std::int32_t laneZ[TRACK_WIDTH];
        const std::int32_t deckY = segmentDeckHeight(route, segment);
        for (std::int32_t lane = -TRACK_WIDTH / 2;
             lane <= TRACK_WIDTH / 2; ++lane) {
            const std::int64_t worldX = centerX +
                static_cast<std::int64_t>(sideX) * lane;
            const std::int64_t worldZ = centerZ +
                static_cast<std::int64_t>(sideZ) * lane;
            if (worldX < minCoordinate || worldX > maxCoordinate ||
                worldZ < minCoordinate || worldZ > maxCoordinate)
                return false;
            const std::int32_t slot = lane + TRACK_WIDTH / 2;
            laneX[slot] = static_cast<std::int32_t>(worldX);
            laneZ[slot] = static_cast<std::int32_t>(worldZ);
        }
        if (deckY == std::numeric_limits<std::int32_t>::max()) return false;

        // One constant segment height removes the repeated up/down road steps.
        // All five lanes and all 25 samples share this elevation.
        for (std::int32_t lane = 0; lane < TRACK_WIDTH; ++lane) {
            placeDeckCell(chunk, route, laneX[lane], laneZ[lane], deckY);
        }

        // Clear a one-block foliage halo around the road as well; tree crowns
        // can extend beyond their trunk and otherwise overhang the track.
        for (std::int32_t lane = -TRACK_WIDTH / 2 - TREE_CLEARANCE_RADIUS;
             lane <= TRACK_WIDTH / 2 + TREE_CLEARANCE_RADIUS; ++lane) {
            const std::int64_t x = centerX +
                static_cast<std::int64_t>(sideX) * lane;
            const std::int64_t z = centerZ +
                static_cast<std::int64_t>(sideZ) * lane;
            if (x < minCoordinate || x > maxCoordinate ||
                z < minCoordinate || z > maxCoordinate) continue;
            const std::int32_t wx = static_cast<std::int32_t>(x);
            const std::int32_t wz = static_cast<std::int32_t>(z);
            clearTreeColumn(chunk, wx, wz, deckY,
                            route.surfaceHeightAt(wx, wz));
        }
    }
    return true;
}

bool RouteTrackGenerator::deckHeightAt(std::int32_t worldX, std::int32_t worldZ,
                                      std::int32_t* deckY) const {
    if (!deckY) return false;
    for (std::uint32_t index = 0; index < 8u; ++index) {
        RouteSegment segment;
        if (!route.segmentAt(index, &segment)) break;
        std::int32_t distance = 0;
        std::int32_t lateral = 0;
        switch (segment.direction) {
            case RouteDirection::NORTH:
                distance = worldZ - segment.startZ;
                lateral = worldX - segment.startX;
                break;
            case RouteDirection::EAST:
                distance = worldX - segment.startX;
                lateral = worldZ - segment.startZ;
                break;
            case RouteDirection::SOUTH:
                distance = segment.startZ - worldZ;
                lateral = worldX - segment.startX;
                break;
            case RouteDirection::WEST:
                distance = segment.startX - worldX;
                lateral = worldZ - segment.startZ;
                break;
        }
        if (distance < 0 || distance > RoutePlanner::SEGMENT_LENGTH ||
            lateral < -TRACK_WIDTH / 2 || lateral > TRACK_WIDTH / 2) continue;
        const std::int32_t surface = segmentDeckHeight(route, segment);
        if (surface == std::numeric_limits<std::int32_t>::max()) return false;
        *deckY = surface;
        return true;
    }
    return false;
}
