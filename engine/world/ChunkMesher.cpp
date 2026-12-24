#include "ChunkMesher.hpp"
#include <limits>

namespace {
bool addOne(std::int32_t value, std::int32_t& result) {
    if (value == std::numeric_limits<std::int32_t>::max()) return false;
    result = value + 1;
    return true;
}

bool subtractOne(std::int32_t value, std::int32_t& result) {
    if (value == std::numeric_limits<std::int32_t>::min()) return false;
    result = value - 1;
    return true;
}

bool isExpectedNeighbor(const ChunkData* neighbor,
                        const ChunkCoord& current, BlockFace face) {
    if (!neighbor) return false;
    ChunkCoord expected = current;
    switch (face) {
        case BlockFace::WEST:
            if (!subtractOne(current.x, expected.x)) return false;
            break;
        case BlockFace::EAST:
            if (!addOne(current.x, expected.x)) return false;
            break;
        case BlockFace::BOTTOM:
            if (!subtractOne(current.y, expected.y)) return false;
            break;
        case BlockFace::TOP:
            if (!addOne(current.y, expected.y)) return false;
            break;
        case BlockFace::NORTH:
            if (!subtractOne(current.z, expected.z)) return false;
            break;
        case BlockFace::SOUTH:
            if (!addOne(current.z, expected.z)) return false;
            break;
        default:
            return false;
    }
    return neighbor->position() == expected;
}

const ChunkData* neighborFor(const ChunkNeighbors& neighbors, BlockFace face) {
    switch (face) {
        case BlockFace::WEST: return neighbors.west;
        case BlockFace::EAST: return neighbors.east;
        case BlockFace::BOTTOM: return neighbors.bottom;
        case BlockFace::TOP: return neighbors.top;
        case BlockFace::NORTH: return neighbors.north;
        case BlockFace::SOUTH: return neighbors.south;
        default: return 0;
    }
}

BlockId adjacentBlock(const ChunkData& chunk, const ChunkNeighbors& neighbors,
                      int x, int y, int z, BlockFace face) {
    int nx = x;
    int ny = y;
    int nz = z;
    switch (face) {
        case BlockFace::WEST: --nx; break;
        case BlockFace::EAST: ++nx; break;
        case BlockFace::BOTTOM: --ny; break;
        case BlockFace::TOP: ++ny; break;
        case BlockFace::NORTH: --nz; break;
        case BlockFace::SOUTH: ++nz; break;
        default: return static_cast<BlockId>(BlockType::AIR);
    }

    if (chunk.contains(nx, ny, nz)) return chunk.get(nx, ny, nz);

    const ChunkData* neighbor = neighborFor(neighbors, face);
    if (!isExpectedNeighbor(neighbor, chunk.position(), face))
        return static_cast<BlockId>(BlockType::AIR);

    switch (face) {
        case BlockFace::WEST: return neighbor->get(ChunkData::WIDTH - 1, y, z);
        case BlockFace::EAST: return neighbor->get(0, y, z);
        case BlockFace::BOTTOM: return neighbor->get(x, ChunkData::HEIGHT - 1, z);
        case BlockFace::TOP: return neighbor->get(x, 0, z);
        case BlockFace::NORTH: return neighbor->get(x, y, ChunkData::DEPTH - 1);
        case BlockFace::SOUTH: return neighbor->get(x, y, 0);
        default: return static_cast<BlockId>(BlockType::AIR);
    }
}
}

bool ChunkMesher::isVisibleBlock(BlockId id) {
    // First pass: every non-air block occludes its neighbours.
    // Cutout/transparent render classes will receive specialised rules later.
    return id != static_cast<BlockId>(BlockType::AIR);
}

ChunkMesh ChunkMesher::build(const ChunkData& chunk,
                             const ChunkNeighbors& neighbors) {
    ChunkMesh mesh;
    // Grow only when visible faces are emitted; empty chunks allocate no face buffer.

    const BlockFace directions[6] = {
        BlockFace::TOP, BlockFace::BOTTOM, BlockFace::NORTH,
        BlockFace::SOUTH, BlockFace::EAST, BlockFace::WEST
    };

    for (int y = 0; y < ChunkData::HEIGHT; ++y) {
        for (int z = 0; z < ChunkData::DEPTH; ++z) {
            for (int x = 0; x < ChunkData::WIDTH; ++x) {
                const BlockId block = chunk.get(x, y, z);
                if (!isVisibleBlock(block)) continue;

                for (int i = 0; i < 6; ++i) {
                    const BlockFace face = directions[i];
                    if (isVisibleBlock(adjacentBlock(chunk, neighbors, x, y, z, face)))
                        continue;

                    VoxelFace quad;
                    quad.x = static_cast<std::uint8_t>(x);
                    quad.y = static_cast<std::uint8_t>(y);
                    quad.z = static_cast<std::uint8_t>(z);
                    quad.face = face;
                    quad.block = block;
                    mesh.faces.push_back(quad);
                }
            }
        }
    }
    return mesh;
}
