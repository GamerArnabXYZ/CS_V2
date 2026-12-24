#ifndef CRAFTSPRINT_WORLD_CHUNK_MESHER_HPP
#define CRAFTSPRINT_WORLD_CHUNK_MESHER_HPP

#include "Chunk.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

// One visible unit face. Coordinates are chunk-local block coordinates.
// The renderer expands this compact record into four vertices when uploading.
struct VoxelFace {
    std::uint8_t x;
    std::uint8_t y;
    std::uint8_t z;
    BlockFace face;
    BlockId block;
};

struct ChunkNeighbors {
    const ChunkData* west;
    const ChunkData* east;
    const ChunkData* bottom;
    const ChunkData* top;
    const ChunkData* north;
    const ChunkData* south;

    ChunkNeighbors()
        : west(0), east(0), bottom(0), top(0), north(0), south(0) {}
};

struct ChunkMesh {
    std::vector<VoxelFace> faces;

    std::size_t faceCount() const { return faces.size(); }
    void clear() { faces.clear(); }
};

class ChunkMesher {
public:
    // Missing neighbors are treated as AIR, so boundary faces remain visible.
    // Supplying a correctly positioned neighbor suppresses shared internal faces.
    static ChunkMesh build(const ChunkData& chunk,
                           const ChunkNeighbors& neighbors = ChunkNeighbors());

private:
    static bool isVisibleBlock(BlockId id);
};

#endif
