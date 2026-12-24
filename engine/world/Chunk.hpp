#ifndef CRAFTSPRINT_WORLD_CHUNK_HPP
#define CRAFTSPRINT_WORLD_CHUNK_HPP

#include "Block.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

struct ChunkCoord {
    std::int32_t x;
    std::int32_t y;
    std::int32_t z;

    ChunkCoord() : x(0), y(0), z(0) {}
    ChunkCoord(std::int32_t cx, std::int32_t cy, std::int32_t cz)
        : x(cx), y(cy), z(cz) {}

    bool operator==(const ChunkCoord& other) const {
        return x == other.x && y == other.y && z == other.z;
    }
    bool operator!=(const ChunkCoord& other) const { return !(*this == other); }
};

// Initial dimensions are deliberately modest and can be tuned after profiling.
class ChunkData {
public:
    static const int WIDTH = 16;
    static const int HEIGHT = 16;
    static const int DEPTH = 16;
    static const std::size_t CELL_COUNT =
        static_cast<std::size_t>(WIDTH) * HEIGHT * DEPTH;

    explicit ChunkData(const ChunkCoord& chunkCoord = ChunkCoord())
        : coord(chunkCoord), cells(CELL_COUNT, static_cast<BlockId>(BlockType::AIR)) {}

    const ChunkCoord& position() const { return coord; }

    bool contains(int x, int y, int z) const {
        return x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT && z >= 0 && z < DEPTH;
    }

    bool set(int x, int y, int z, BlockId id) {
        if (!contains(x, y, z)) return false;
        cells[indexOf(x, y, z)] = id;
        return true;
    }

    BlockId get(int x, int y, int z) const {
        if (!contains(x, y, z)) return static_cast<BlockId>(BlockType::AIR);
        return cells[indexOf(x, y, z)];
    }

    const std::vector<BlockId>& rawCells() const { return cells; }

private:
    ChunkCoord coord;
    std::vector<BlockId> cells;

    static std::size_t indexOf(int x, int y, int z) {
        return (static_cast<std::size_t>(y) * DEPTH + static_cast<std::size_t>(z)) *
                   WIDTH +
               static_cast<std::size_t>(x);
    }
};

#endif
