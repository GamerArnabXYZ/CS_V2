#ifndef CRAFTSPRINT_WORLD_ROUTE_TRACK_GENERATOR_HPP
#define CRAFTSPRINT_WORLD_ROUTE_TRACK_GENERATOR_HPP

#include "Chunk.hpp"
#include "RoutePlanner.hpp"
#include <cstdint>

// Writes a deterministic five-block-wide voxel deck for one planned route segment.
// The deck follows the sampled terrain and clears two blocks of runner headroom.
class RouteTrackGenerator {
public:
    RouteTrackGenerator(std::uint32_t seed, std::int32_t baseHeight = 28,
                        std::int32_t amplitude = 24,
                        std::int32_t featureScale = 22);

    bool generateSegment(ChunkData& chunk, const RouteSegment& segment) const;
    bool deckHeightAt(std::int32_t worldX, std::int32_t worldZ, std::int32_t* deckY) const;

    static const std::int32_t TRACK_WIDTH = 5;
    static const std::int32_t RUNNER_HEADROOM = 2;
    static const std::int32_t TREE_CLEARANCE_RADIUS = 3;

private:
    RoutePlanner route;
};

#endif
