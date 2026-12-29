#ifndef CRAFTSPRINT_WORLD_ROUTE_PLANNER_HPP
#define CRAFTSPRINT_WORLD_ROUTE_PLANNER_HPP

#include "TerrainGenerator.hpp"
#include <cstdint>

enum class RouteDirection : std::uint8_t {
    NORTH = 0,
    EAST = 1,
    SOUTH = 2,
    WEST = 3
};

enum class RouteSegmentKind : std::uint8_t {
    STRAIGHT = 0,
    TURN_LEFT = 1,
    TURN_RIGHT = 2
};

// Stable world-space centerline segments. Terrain and block construction remain
// separate so the planner can be tested without renderer or gameplay state.
enum { ROUTE_SEGMENT_LENGTH = 24 };

struct RouteSegment {
    std::uint32_t index;
    RouteSegmentKind kind;
    RouteDirection direction;
    std::int32_t startX;
    std::int32_t startZ;
    std::int32_t endX;
    std::int32_t endZ;
    std::int32_t startSurfaceY;
    std::int32_t endSurfaceY;
    std::int32_t surfaceSamples[ROUTE_SEGMENT_LENGTH + 1];
    std::int32_t minSurfaceY;
    std::int32_t maxSurfaceY;
    std::uint32_t maximumSurfaceStep;

    RouteSegment()
        : index(0), kind(RouteSegmentKind::STRAIGHT),
          direction(RouteDirection::NORTH), startX(0), startZ(0),
          endX(0), endZ(0), startSurfaceY(0), endSurfaceY(0),
          minSurfaceY(0), maxSurfaceY(0), maximumSurfaceStep(0) {
        for (std::int32_t i = 0; i <= ROUTE_SEGMENT_LENGTH; ++i)
            surfaceSamples[i] = 0;
    }
};

class RoutePlanner {
public:
    static const std::int32_t SEGMENT_LENGTH = ROUTE_SEGMENT_LENGTH;
    static const std::int32_t DEFAULT_TRACK_WIDTH = 5;

    RoutePlanner(std::uint32_t seed, std::int32_t baseHeight = 28,
                 std::int32_t amplitude = 24, std::int32_t featureScale = 22);

    // Returns false for an invalid output pointer or an index that cannot be
    // represented safely in signed world coordinates.
    bool segmentAt(std::uint32_t index, RouteSegment* output) const;

    std::int32_t surfaceHeightAt(std::int32_t worldX,
                                 std::int32_t worldZ) const;

private:
    std::uint32_t routeSeed;
    TerrainGenerator terrain;
};

#endif
