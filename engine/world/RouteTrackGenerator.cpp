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
    const std::int64_t lastY = std::max(
        static_cast<std::int64_t>(deckY) + 32,
        static_cast<std::int64_t>(surfaceY) + 16);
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

// Sample the five terrain columns across one road row. The median avoids
// letting a single ravine edge or isolated bump dictate the full road height.
std::int32_t rawDeckHeightAt(const RoutePlanner& route,
                            const RouteSegment& segment,
                            std::int32_t along) {
    std::int32_t stepX = 0, stepZ = 0, sideX = 0, sideZ = 0;
    switch (segment.direction) {
        case RouteDirection::NORTH: stepZ = 1; sideX = 1; break;
        case RouteDirection::EAST: stepX = 1; sideZ = 1; break;
        case RouteDirection::SOUTH: stepZ = -1; sideX = 1; break;
        case RouteDirection::WEST: stepX = -1; sideZ = 1; break;
    }
    std::int32_t heights[RouteTrackGenerator::TRACK_WIDTH];
    for (std::int32_t lane = -RouteTrackGenerator::TRACK_WIDTH / 2;
         lane <= RouteTrackGenerator::TRACK_WIDTH / 2; ++lane) {
        const std::int64_t x = static_cast<std::int64_t>(segment.startX) +
            static_cast<std::int64_t>(stepX) * along +
            static_cast<std::int64_t>(sideX) * lane;
        const std::int64_t z = static_cast<std::int64_t>(segment.startZ) +
            static_cast<std::int64_t>(stepZ) * along +
            static_cast<std::int64_t>(sideZ) * lane;
        if (x < std::numeric_limits<std::int32_t>::min() ||
            x > std::numeric_limits<std::int32_t>::max() ||
            z < std::numeric_limits<std::int32_t>::min() ||
            z > std::numeric_limits<std::int32_t>::max())
            return std::numeric_limits<std::int32_t>::max();
        heights[lane + RouteTrackGenerator::TRACK_WIDTH / 2] =
            route.surfaceHeightAt(static_cast<std::int32_t>(x),
                                  static_cast<std::int32_t>(z));
    }
    std::sort(heights, heights + RouteTrackGenerator::TRACK_WIDTH);
    return heights[RouteTrackGenerator::TRACK_WIDTH / 2];
}

// Build one deterministic terrain-following profile for a segment. Previous
// segments are evaluated once so adjacent endpoints remain identical without
// repeating terrain sampling for every lane/chunk write.
bool buildSegmentProfile(const RoutePlanner& route,
                         const RouteSegment& requested,
                         std::int32_t output[RoutePlanner::SEGMENT_LENGTH + 1]) {
    std::int32_t acceptedHeight = 0;
    for (std::uint32_t index = 0; index <= requested.index; ++index) {
        RouteSegment candidate;
        if (!route.segmentAt(index, &candidate)) return false;
        if (index == 0u) {
            acceptedHeight = rawDeckHeightAt(route, candidate, 0);
            if (acceptedHeight == std::numeric_limits<std::int32_t>::max())
                return false;
        }
        if (index == requested.index) output[0] = acceptedHeight;
        // Cache the row samples so a short, deep terrain depression can be
        // recognized as a ravine rather than converted into a long staircase.
        std::int32_t rawHeights[RoutePlanner::SEGMENT_LENGTH + 1];
        rawHeights[0] = acceptedHeight;
        for (std::int32_t distance = 1;
             distance <= RoutePlanner::SEGMENT_LENGTH; ++distance) {
            rawHeights[distance] = rawDeckHeightAt(route, candidate, distance);
            if (rawHeights[distance] == std::numeric_limits<std::int32_t>::max())
                return false;
        }

        std::int32_t distance = 1;
        while (distance <= RoutePlanner::SEGMENT_LENGTH) {
            // Bridge only a clear valley: the terrain falls at least four
            // blocks below the current deck and returns close to that level
            // within this segment. The span stays level; edge piers are added
            // later by placeDeckCell at regular longitudinal intervals.
            if (rawHeights[distance] <= acceptedHeight - 4) {
                std::int32_t recovery = distance + 1;
                while (recovery <= RoutePlanner::SEGMENT_LENGTH &&
                       rawHeights[recovery] < acceptedHeight - 1)
                    ++recovery;
                bool clearSpan = recovery <= RoutePlanner::SEGMENT_LENGTH;
                for (std::int32_t sample = distance;
                     clearSpan && sample <= recovery; ++sample) {
                    if (rawHeights[sample] > acceptedHeight + 1)
                        clearSpan = false;
                }
                if (clearSpan) {
                    for (std::int32_t sample = distance; sample <= recovery; ++sample) {
                        if (index == requested.index) output[sample] = acceptedHeight;
                    }
                    distance = recovery + 1;
                    continue;
                }
            }

            acceptedHeight = std::max(acceptedHeight - 1,
                std::min(acceptedHeight + 1, rawHeights[distance]));
            if (index == requested.index) output[distance] = acceptedHeight;
            ++distance;
        }
    }
    return true;
}

void placeDeckCell(ChunkData& chunk, const RoutePlanner& route,
                   std::int32_t x, std::int32_t z, std::int32_t deckY,
                   bool addBridgePier) {
    const std::int32_t surfaceY = route.surfaceHeightAt(x, z);
    const std::int64_t gap = static_cast<std::int64_t>(deckY) - surfaceY;
    // The running surface sits at the natural ground surface. Small low spots
    // receive a short fill; larger drops use sparse supports only at bridge
    // edges. Higher terrain is cut back to leave runner headroom.
    if (gap > 0 && gap <= 2) {
        for (std::int64_t y = static_cast<std::int64_t>(surfaceY) + 1;
             y < deckY; ++y)
            setWorldCell(chunk, x, static_cast<std::int32_t>(y), z,
                         BlockType::COBBLESTONE);
    } else if (gap > 2 && addBridgePier) {
        for (std::int64_t y = static_cast<std::int64_t>(surfaceY) + 1;
             y < deckY; ++y) {
            if (y > std::numeric_limits<std::int32_t>::max()) break;
            setWorldCell(chunk, x, static_cast<std::int32_t>(y), z,
                         BlockType::COBBLESTONE);
        }
    }
    setWorldCell(chunk, x, deckY, z, BlockType::TRACK_DECK);
    const std::int64_t clearanceTop = std::max(
        static_cast<std::int64_t>(deckY) + 2,
        static_cast<std::int64_t>(surfaceY) + 2);
    for (std::int64_t y = static_cast<std::int64_t>(deckY) + 1;
         y <= clearanceTop && y <= std::numeric_limits<std::int32_t>::max(); ++y)
        setWorldCell(chunk, x, static_cast<std::int32_t>(y), z, BlockType::AIR);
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

    std::int32_t segmentProfile[RoutePlanner::SEGMENT_LENGTH + 1];
    if (!buildSegmentProfile(route, segment, segmentProfile)) return false;
    const std::int32_t segmentDeckY =
        segmentProfile[RoutePlanner::SEGMENT_LENGTH];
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
        const std::int32_t deckY = segmentProfile[distance];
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

        // Every lane shares the terrain-aware profile for this row. Ravine
        // spans remain level while ordinary terrain transitions stay graded.
        for (std::int32_t lane = 0; lane < TRACK_WIDTH; ++lane) {
            const bool pierLane = (lane == 0 || lane == TRACK_WIDTH - 1);
            const bool pierSpacing = (distance % 4 == 0) ||
                distance == RoutePlanner::SEGMENT_LENGTH;
            placeDeckCell(chunk, route, laneX[lane], laneZ[lane], deckY,
                          pierLane && pierSpacing);
        }

        // Clear a one-block foliage halo around the road as well; tree crowns
        // can extend beyond their trunk and otherwise overhang the track.
        for (std::int32_t lane = -TRACK_WIDTH / 2 - TREE_CLEARANCE_RADIUS - 2;
             lane <= TRACK_WIDTH / 2 + TREE_CLEARANCE_RADIUS + 2; ++lane) {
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

    // Clear the foliage halo slightly beyond both segment endpoints too.
    // This prevents a tree crown from being sliced where the currently loaded
    // route window begins or ends; future streamed segments overlap this buffer.
    for (std::int32_t distance = -2;
         distance <= RoutePlanner::SEGMENT_LENGTH + 2; ++distance) {
        if (distance >= 0 && distance <= RoutePlanner::SEGMENT_LENGTH) continue;
        const std::int64_t centerX = static_cast<std::int64_t>(segment.startX) +
            static_cast<std::int64_t>(stepX) * distance;
        const std::int64_t centerZ = static_cast<std::int64_t>(segment.startZ) +
            static_cast<std::int64_t>(stepZ) * distance;
        if (centerX < minCoordinate || centerX > maxCoordinate ||
            centerZ < minCoordinate || centerZ > maxCoordinate) continue;
        const std::int32_t edgeDistance = distance < 0 ? 0 : RoutePlanner::SEGMENT_LENGTH;
        const std::int32_t edgeDeckY = segmentProfile[edgeDistance];
        for (std::int32_t lane = -TRACK_WIDTH / 2 - TREE_CLEARANCE_RADIUS - 2;
             lane <= TRACK_WIDTH / 2 + TREE_CLEARANCE_RADIUS + 2; ++lane) {
            const std::int64_t x = centerX +
                static_cast<std::int64_t>(sideX) * lane;
            const std::int64_t z = centerZ +
                static_cast<std::int64_t>(sideZ) * lane;
            if (x < minCoordinate || x > maxCoordinate ||
                z < minCoordinate || z > maxCoordinate) continue;
            const std::int32_t wx = static_cast<std::int32_t>(x);
            const std::int32_t wz = static_cast<std::int32_t>(z);
            clearTreeColumn(chunk, wx, wz, edgeDeckY,
                            route.surfaceHeightAt(wx, wz));
        }
    }

    // A straight strip entering a 90-degree turn only touches the outgoing
    // strip along one narrow line. Fill a 5x5 voxel apron at the shared
    // endpoint so the inside corner cannot expose a triangular terrain gap.
    if (segment.kind != RouteSegmentKind::STRAIGHT) {
        RouteSegment outgoing;
        std::int32_t outgoingProfile[RoutePlanner::SEGMENT_LENGTH + 1];
        const std::int32_t cornerDeckY =
            route.segmentAt(segment.index + 1u, &outgoing) &&
            buildSegmentProfile(route, outgoing, outgoingProfile)
                ? outgoingProfile[0] : segmentDeckY;
        for (std::int32_t sideZ = -TRACK_WIDTH / 2;
             sideZ <= TRACK_WIDTH / 2; ++sideZ) {
            for (std::int32_t sideX = -TRACK_WIDTH / 2;
                 sideX <= TRACK_WIDTH / 2; ++sideX) {
                const std::int64_t x = static_cast<std::int64_t>(segment.endX) + sideX;
                const std::int64_t z = static_cast<std::int64_t>(segment.endZ) + sideZ;
                if (x < minCoordinate || x > maxCoordinate ||
                    z < minCoordinate || z > maxCoordinate) continue;
                const bool corner = (sideX == -TRACK_WIDTH / 2 ||
                    sideX == TRACK_WIDTH / 2) &&
                    (sideZ == -TRACK_WIDTH / 2 ||
                     sideZ == TRACK_WIDTH / 2);
                placeDeckCell(chunk, route, static_cast<std::int32_t>(x),
                    static_cast<std::int32_t>(z), cornerDeckY, corner);
            }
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
        // At a shared endpoint prefer the outgoing segment's deck height.
        // This keeps collision/landing queries aligned with the corner apron.
        if (distance == RoutePlanner::SEGMENT_LENGTH && index + 1u < 8u) {
            RouteSegment outgoing;
            if (route.segmentAt(index + 1u, &outgoing)) continue;
        }
        std::int32_t profile[RoutePlanner::SEGMENT_LENGTH + 1];
        if (!buildSegmentProfile(route, segment, profile)) return false;
        *deckY = profile[distance];
        return true;
    }
    return false;
}
