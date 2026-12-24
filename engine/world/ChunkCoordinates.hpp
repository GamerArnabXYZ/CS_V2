#ifndef CRAFTSPRINT_WORLD_CHUNK_COORDINATES_HPP
#define CRAFTSPRINT_WORLD_CHUNK_COORDINATES_HPP

#include "Chunk.hpp"
#include <cstdint>

// Convert signed world coordinates using mathematical floor division.
// C++ integer division truncates toward zero, which causes negative-world seams.
inline std::int32_t floorDivWorld(std::int32_t value, std::int32_t divisor) {
    if (divisor <= 0) return 0;
    std::int32_t quotient = value / divisor;
    const std::int32_t remainder = value % divisor;
    if (remainder < 0) --quotient;
    return quotient;
}

inline std::int32_t floorModWorld(std::int32_t value, std::int32_t divisor) {
    if (divisor <= 0) return 0;
    const std::int32_t remainder = value % divisor;
    return remainder < 0 ? remainder + divisor : remainder;
}

struct LocalBlockCoord {
    std::uint8_t x;
    std::uint8_t y;
    std::uint8_t z;

    LocalBlockCoord() : x(0), y(0), z(0) {}
    LocalBlockCoord(std::uint8_t lx, std::uint8_t ly, std::uint8_t lz)
        : x(lx), y(ly), z(lz) {}
};

inline ChunkCoord worldToChunkCoord(std::int32_t worldX,
                                    std::int32_t worldY,
                                    std::int32_t worldZ) {
    return ChunkCoord(
        floorDivWorld(worldX, ChunkData::WIDTH),
        floorDivWorld(worldY, ChunkData::HEIGHT),
        floorDivWorld(worldZ, ChunkData::DEPTH));
}

inline LocalBlockCoord worldToLocalCoord(std::int32_t worldX,
                                         std::int32_t worldY,
                                         std::int32_t worldZ) {
    return LocalBlockCoord(
        static_cast<std::uint8_t>(floorModWorld(worldX, ChunkData::WIDTH)),
        static_cast<std::uint8_t>(floorModWorld(worldY, ChunkData::HEIGHT)),
        static_cast<std::uint8_t>(floorModWorld(worldZ, ChunkData::DEPTH)));
}

#endif
