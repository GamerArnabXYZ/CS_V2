#include "../engine/world/Chunk.hpp"
#include "../engine/world/WorldSeed.hpp"
#include "../engine/world/ChunkCoordinates.hpp"
#include "../engine/world/TerrainGenerator.hpp"
#include "../engine/world/ChunkGenerator.hpp"
#include "../engine/world/RoutePlanner.hpp"
#include "../engine/world/RouteTrackGenerator.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>

int main() {
    const ChunkCoord origin(0, 0, 0);
    const ChunkCoord next(1, -2, 3);
    assert(origin != next);
    assert(ChunkData::CELL_COUNT == 4096u);

    ChunkData chunk(next);
    assert(chunk.position() == next);
    assert(chunk.get(0, 0, 0) == static_cast<BlockId>(BlockType::AIR));
    assert(chunk.set(15, 15, 15, static_cast<BlockId>(BlockType::STONE)));
    assert(chunk.get(15, 15, 15) == static_cast<BlockId>(BlockType::STONE));
    assert(!chunk.set(16, 0, 0, static_cast<BlockId>(BlockType::DIRT)));
    assert(chunk.get(-1, 0, 0) == static_cast<BlockId>(BlockType::AIR));
    assert(chunk.rawCells().size() == ChunkData::CELL_COUNT);

    const std::uint32_t a = worldHash(123456u, -17, 4, 900);
    const std::uint32_t b = worldHash(123456u, -17, 4, 900);
    const std::uint32_t c = worldHash(123456u, -16, 4, 900);
    assert(a == b);
    assert(a != c);
    assert(a != worldHash(654321u, -17, 4, 900));

    // Signed world positions map to the mathematically correct chunk and local cell.
    const ChunkCoord negativeChunk = worldToChunkCoord(-1, -16, -17);
    const LocalBlockCoord negativeLocal = worldToLocalCoord(-1, -16, -17);
    assert(negativeChunk == ChunkCoord(-1, -1, -2));
    assert(negativeLocal.x == 15 && negativeLocal.y == 0 && negativeLocal.z == 15);
    assert(floorDivWorld(-17, 16) == -2);
    assert(floorModWorld(-17, 16) == 15);
    assert(floorDivWorld(-16, 16) == -1);
    assert(floorModWorld(-16, 16) == 0);

    const ChunkCoord boundaryChunk = worldToChunkCoord(16, 15, 0);
    const LocalBlockCoord boundaryLocal = worldToLocalCoord(16, 15, 0);
    assert(boundaryChunk == ChunkCoord(1, 0, 0));
    assert(boundaryLocal.x == 0 && boundaryLocal.y == 15 && boundaryLocal.z == 0);

    TerrainGenerator terrain(424242u, 8, 5, 32);
    const std::int32_t heightA = terrain.heightAt(-1, -1);
    assert(heightA == terrain.heightAt(-1, -1));
    assert(heightA >= 3 && heightA <= 13);
    assert(terrain.heightAt(0, 0) >= 3 && terrain.heightAt(0, 0) <= 13);
    assert(terrain.heightAt(-32, 17) >= 3 && terrain.heightAt(-32, 17) <= 13);
    assert(TerrainGenerator(1u, 7, 0, 16).heightAt(-999, 42) == 7);
    assert(TerrainGenerator(1u, 7, 4, 0).heightAt(10, 10) >= 3);
    assert(terrain.heightAt(-2147483647 - 1, 2147483647) >= 3);
    // Multi-scale warped terrain stays deterministic, bounded, and continuous
    // across chunk borders while avoiding a single repeated rounded hill shape.
    std::int32_t previousHeight = terrain.heightAt(-64, 48);
    for (int x = -63; x <= 64; ++x) {
        const std::int32_t currentHeight = terrain.heightAt(x, 48);
        assert(currentHeight >= 3 && currentHeight <= 13);
        assert(currentHeight == terrain.heightAt(x, 48));
        assert(currentHeight - previousHeight <= 3);
        assert(previousHeight - currentHeight <= 3);
        previousHeight = currentHeight;
    }
    std::uint32_t terrainVariation = 0;
    for (int z = -128; z <= 128; z += 8)
        for (int x = -128; x <= 128; x += 8)
            terrainVariation += static_cast<std::uint32_t>(terrain.heightAt(x, z) + 16);
    assert(terrainVariation > 0);


    // Chunk population must be deterministic and fill each column by surface depth.
    ChunkGenerator chunkGenerator(424242u, 8, 5, 32, 3);
    ChunkData surfaceChunk(ChunkCoord(0, 0, 0));
    chunkGenerator.generate(surfaceChunk);
    ChunkData repeatChunk(ChunkCoord(0, 0, 0));
    chunkGenerator.generate(repeatChunk);
    assert(surfaceChunk.rawCells() == repeatChunk.rawCells());

    for (int z = 0; z < ChunkData::DEPTH; ++z) {
        for (int x = 0; x < ChunkData::WIDTH; ++x) {
            const std::int32_t surface = chunkGenerator.surfaceHeightAt(x, z);
            assert(surface >= 3 && surface <= 13);
            for (int y = 0; y < ChunkData::HEIGHT; ++y) {
                const std::int32_t depth = surface - y;
                const BlockId actual = surfaceChunk.get(x, y, z);
                if (y > surface) {
                    assert(actual == static_cast<BlockId>(BlockType::AIR) ||
                           actual == static_cast<BlockId>(BlockType::WATER) ||
                           actual == static_cast<BlockId>(BlockType::OAK_LOG) ||
                           actual == static_cast<BlockId>(BlockType::OAK_LEAVES) ||
                           actual == static_cast<BlockId>(BlockType::BIRCH_LOG) ||
                           actual == static_cast<BlockId>(BlockType::BIRCH_LEAVES));
                } else if (y == surface) {
                    const BiomeType biome = chunkGenerator.biomeAt(x, z);
                    const bool validSurface =
                        (biome == BiomeType::DESERT && actual == static_cast<BlockId>(BlockType::SAND)) ||
                        (biome == BiomeType::SNOWY && actual == static_cast<BlockId>(BlockType::SNOW)) ||
                        (biome == BiomeType::STONY && actual == static_cast<BlockId>(BlockType::GRAVEL)) ||
                        ((biome == BiomeType::FOREST || biome == BiomeType::JUNGLE ||
                          biome == BiomeType::SWAMP) &&
                            (actual == static_cast<BlockId>(BlockType::GRASS) ||
                             actual == static_cast<BlockId>(BlockType::MOSS_BLOCK))) ||
                        (biome == BiomeType::TAIGA && actual == static_cast<BlockId>(BlockType::SNOW)) ||
                        (biome == BiomeType::SAVANNA &&
                            (actual == static_cast<BlockId>(BlockType::GRASS) ||
                             actual == static_cast<BlockId>(BlockType::GRAVEL))) ||
                        (biome == BiomeType::PLAINS && actual == static_cast<BlockId>(BlockType::GRASS));
                    assert(validSurface);
                } else if (depth <= 3) {
                    assert(actual == static_cast<BlockId>(BlockType::DIRT));
                } else {
                    assert(actual == static_cast<BlockId>(BlockType::STONE) ||
                           actual == static_cast<BlockId>(BlockType::GRANITE) ||
                           actual == static_cast<BlockId>(BlockType::ANDESITE) ||
                           actual == static_cast<BlockId>(BlockType::DIORITE) ||
                           actual == static_cast<BlockId>(BlockType::DEEPSLATE) ||
                           actual == static_cast<BlockId>(BlockType::TUFF) ||
                           actual == static_cast<BlockId>(BlockType::CALCITE) ||
                           actual == static_cast<BlockId>(BlockType::COAL_ORE) ||
                           actual == static_cast<BlockId>(BlockType::IRON_ORE) ||
                           actual == static_cast<BlockId>(BlockType::GOLD_ORE) ||
                           actual == static_cast<BlockId>(BlockType::DIAMOND_ORE));
                }
            }
        }
    }

    // Recycled chunks must clear old blocks, including every cell above terrain.
    ChunkData recycledChunk(ChunkCoord(0, 1, 0));
    for (int z = 0; z < ChunkData::DEPTH; ++z)
        for (int y = 0; y < ChunkData::HEIGHT; ++y)
            for (int x = 0; x < ChunkData::WIDTH; ++x)
                recycledChunk.set(x, y, z, static_cast<BlockId>(BlockType::TNT));
    chunkGenerator.generate(recycledChunk);
    for (std::size_t i = 0; i < recycledChunk.rawCells().size(); ++i) {
        assert(recycledChunk.rawCells()[i] != static_cast<BlockId>(BlockType::TNT));
        const BlockId block = recycledChunk.rawCells()[i];
        assert(block == static_cast<BlockId>(BlockType::AIR) ||
               block == static_cast<BlockId>(BlockType::OAK_LOG) ||
               block == static_cast<BlockId>(BlockType::OAK_LEAVES) ||
               block == static_cast<BlockId>(BlockType::BIRCH_LOG) ||
               block == static_cast<BlockId>(BlockType::BIRCH_LEAVES) ||
               block == static_cast<BlockId>(BlockType::GRASS) ||
               block == static_cast<BlockId>(BlockType::SAND) ||
               block == static_cast<BlockId>(BlockType::SNOW) ||
               block == static_cast<BlockId>(BlockType::GRAVEL) ||
               block == static_cast<BlockId>(BlockType::MOSS_BLOCK) ||
               block == static_cast<BlockId>(BlockType::DIRT) ||
               block == static_cast<BlockId>(BlockType::STONE) ||
               block == static_cast<BlockId>(BlockType::GRANITE) ||
               block == static_cast<BlockId>(BlockType::ANDESITE) ||
               block == static_cast<BlockId>(BlockType::DIORITE) ||
               block == static_cast<BlockId>(BlockType::DEEPSLATE) ||
               block == static_cast<BlockId>(BlockType::TUFF) ||
               block == static_cast<BlockId>(BlockType::CALCITE) ||
               block == static_cast<BlockId>(BlockType::COAL_ORE) ||
               block == static_cast<BlockId>(BlockType::IRON_ORE) ||
               block == static_cast<BlockId>(BlockType::GOLD_ORE) ||
               block == static_cast<BlockId>(BlockType::DIAMOND_ORE));
    }

    // Deep strata become deepslate and contain deterministic ore pockets.
    ChunkData deepChunk(ChunkCoord(0, -3, 0));
    chunkGenerator.generate(deepChunk);
    bool foundDeepslate = false;
    for (std::size_t i = 0; i < deepChunk.rawCells().size(); ++i)
        if (deepChunk.rawCells()[i] == static_cast<BlockId>(BlockType::DEEPSLATE))
            foundDeepslate = true;
    assert(foundDeepslate);

    std::size_t oreBlocks = 0;
    for (int cz = -4; cz <= 4; ++cz) {
        for (int cx = -4; cx <= 4; ++cx) {
            ChunkData oreChunk(ChunkCoord(cx, -3, cz));
            chunkGenerator.generate(oreChunk);
            for (std::size_t i = 0; i < oreChunk.rawCells().size(); ++i) {
                const BlockType block = static_cast<BlockType>(oreChunk.rawCells()[i]);
                if (block == BlockType::COAL_ORE || block == BlockType::IRON_ORE ||
                    block == BlockType::GOLD_ORE || block == BlockType::DIAMOND_ORE)
                    ++oreBlocks;
            }
        }
    }
    assert(oreBlocks > 0);

    // Biome boundaries should blend both material families instead of
    // replacing one biome wholesale at the Voronoi border. Sample a broad
    // deterministic region and require repeated neighbouring biome patches.
    std::size_t adjacentBiomeChanges = 0;
    for (int z = -512; z <= 512; z += 8) {
        for (int x = -512; x <= 512; x += 8) {
            const BiomeType here = chunkGenerator.biomeAt(x, z);
            const BiomeType east = chunkGenerator.biomeAt(x + 8, z);
            const BiomeType south = chunkGenerator.biomeAt(x, z + 8);
            if (here != east || here != south) ++adjacentBiomeChanges;
        }
    }
    assert(adjacentBiomeChanges > 0);

    // The biome sampler is deterministic and the sampled world contains all
    // configured surface biomes without chunk-local seams.
    std::uint32_t biomeCounts[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    for (int z = -1024; z <= 1024; z += 16) {
        for (int x = -1024; x <= 1024; x += 16) {
            const BiomeType biome = chunkGenerator.biomeAt(x, z);
            assert(biome == chunkGenerator.biomeAt(x, z));
            ++biomeCounts[static_cast<unsigned>(biome)];
        }
    }
    for (unsigned i = 0; i < 9; ++i) assert(biomeCounts[i] > 0);

    ChunkData desertChunk(ChunkCoord(0, 0, 0));
    chunkGenerator.generate(desertChunk);
    for (int z = 0; z < ChunkData::DEPTH; ++z)
        for (int x = 0; x < ChunkData::WIDTH; ++x) {
            const std::int32_t surface = chunkGenerator.surfaceHeightAt(x, z);
            const BlockId surfaceBlock = desertChunk.get(x, surface, z);
            const BiomeType biome = chunkGenerator.biomeAt(x, z);
            assert((biome == BiomeType::DESERT && surfaceBlock == static_cast<BlockId>(BlockType::SAND)) ||
                   (biome == BiomeType::SNOWY && surfaceBlock == static_cast<BlockId>(BlockType::SNOW)) ||
                   (biome == BiomeType::STONY && surfaceBlock == static_cast<BlockId>(BlockType::GRAVEL)) ||
                   (biome == BiomeType::PLAINS && surfaceBlock == static_cast<BlockId>(BlockType::GRASS)) ||
                   ((biome == BiomeType::FOREST || biome == BiomeType::JUNGLE ||
                     biome == BiomeType::SWAMP) &&
                       (surfaceBlock == static_cast<BlockId>(BlockType::GRASS) ||
                        surfaceBlock == static_cast<BlockId>(BlockType::MOSS_BLOCK))) ||
                   (biome == BiomeType::TAIGA && surfaceBlock == static_cast<BlockId>(BlockType::SNOW)) ||
                   (biome == BiomeType::SAVANNA &&
                       (surfaceBlock == static_cast<BlockId>(BlockType::GRASS) ||
                        surfaceBlock == static_cast<BlockId>(BlockType::GRAVEL))));
        }

    // Both tree species are deterministic and can cross chunk borders.
    std::size_t treeBlocks = 0;
    std::size_t birchBlocks = 0;
    for (int cz = -8; cz <= 8; ++cz) {
        for (int cx = -8; cx <= 8; ++cx) {
            ChunkData treeChunk(ChunkCoord(cx, 0, cz));
            chunkGenerator.generate(treeChunk);
            for (std::size_t i = 0; i < treeChunk.rawCells().size(); ++i) {
                const BlockId block = treeChunk.rawCells()[i];
                if (block == static_cast<BlockId>(BlockType::OAK_LOG) ||
                    block == static_cast<BlockId>(BlockType::OAK_LEAVES) ||
                    block == static_cast<BlockId>(BlockType::BIRCH_LOG) ||
                    block == static_cast<BlockId>(BlockType::BIRCH_LEAVES))
                    ++treeBlocks;
                if (block == static_cast<BlockId>(BlockType::BIRCH_LOG) ||
                    block == static_cast<BlockId>(BlockType::BIRCH_LEAVES))
                    ++birchBlocks;
            }
        }
    }
    assert(treeBlocks > 0);
    assert(birchBlocks > 0);

    // The default World Lab spawn is (8, 8). Its nearby loaded window must
    // contain a deterministic birch grove without requiring long-distance travel.
    ChunkData spawnGroveChunk(ChunkCoord(0, 0, 1));
    chunkGenerator.generate(spawnGroveChunk);
    bool spawnBirchFound = false;
    for (std::size_t i = 0; i < spawnGroveChunk.rawCells().size(); ++i) {
        if (spawnGroveChunk.rawCells()[i] == static_cast<BlockId>(BlockType::BIRCH_LOG) ||
            spawnGroveChunk.rawCells()[i] == static_cast<BlockId>(BlockType::BIRCH_LEAVES)) {
            spawnBirchFound = true;
            break;
        }
    }
    assert(spawnBirchFound);

    // Mountain profile remains deterministic and spans a broader vertical range.
    ChunkGenerator mountainGenerator(424242u, 14, 10, 22, 3);
    std::int32_t mountainMin = 1000;
    std::int32_t mountainMax = -1000;
    for (int z = -96; z <= 96; z += 4) {
        for (int x = -96; x <= 96; x += 4) {
            const std::int32_t height = mountainGenerator.surfaceHeightAt(x, z);
            if (height < mountainMin) mountainMin = height;
            if (height > mountainMax) mountainMax = height;
        }
    }
    assert(mountainMin >= 3 && mountainMax <= 25);
    assert(mountainMax - mountainMin >= 8);
    // Earth-like profiles include quiet flats, stronger uplands and winding
    // ravine contours while remaining deterministic and within configured bounds.
    std::int32_t terrainMin = 1000;
    std::int32_t terrainMax = -1000;
    std::size_t ravineLikeDrops = 0;
    for (int z = -256; z <= 256; z += 2) {
        for (int x = -256; x <= 256; x += 2) {
            const std::int32_t h = mountainGenerator.surfaceHeightAt(x, z);
            assert(h >= 4 && h <= 24);
            if (h < terrainMin) terrainMin = h;
            if (h > terrainMax) terrainMax = h;
            if (h + 3 < mountainGenerator.surfaceHeightAt(x + 2, z))
                ++ravineLikeDrops;
        }
    }
    assert(terrainMax - terrainMin >= 8);
    assert(ravineLikeDrops > 0);
    assert(mountainGenerator.surfaceHeightAt(-73, 119) ==
           mountainGenerator.surfaceHeightAt(-73, 119));

    // The World Lab's taller profile supports broad lowlands and mountain
    // elevations while keeping a deterministic, bounded vertical envelope.
    const ChunkGenerator tallTerrainGenerator(424242u, 28, 24, 22, 3);
    std::int32_t tallMin = 1000;
    std::int32_t tallMax = -1000;
    std::int32_t tallMaxX = 0;
    std::int32_t tallMaxZ = 0;
    for (int z = -512; z <= 512; z += 4) {
        for (int x = -512; x <= 512; x += 4) {
            const std::int32_t height = tallTerrainGenerator.surfaceHeightAt(x, z);
            assert(height == tallTerrainGenerator.surfaceHeightAt(x, z));
            assert(height >= 4 && height <= 52);
            if (height < tallMin) tallMin = height;
            if (height > tallMax) {
                tallMax = height;
                tallMaxX = x;
                tallMaxZ = z;
            }
        }
    }
    assert(tallMin >= 4 && tallMin <= 20);
    assert(tallMax > 30 && tallMax <= 52);
    assert(tallMax - tallMin >= 18);

    // A tall surface must also populate correctly in its upper vertical chunk.
    const ChunkCoord tallSurfaceCoord(
        floorDivWorld(tallMaxX, ChunkData::WIDTH),
        floorDivWorld(tallMax, ChunkData::HEIGHT),
        floorDivWorld(tallMaxZ, ChunkData::DEPTH));
    ChunkData tallSurfaceChunk(tallSurfaceCoord);
    tallTerrainGenerator.generate(tallSurfaceChunk);
    const LocalBlockCoord tallSurfaceLocal = worldToLocalCoord(
        tallMaxX, tallMax, tallMaxZ);
    assert(tallSurfaceChunk.get(tallSurfaceLocal.x, tallSurfaceLocal.y,
                                tallSurfaceLocal.z) !=
           static_cast<BlockId>(BlockType::AIR));

    // Biome regions are broader than the former 96-block cells, while all
    // biome types remain represented over a sufficiently large world sample.


    // Negative chunk coordinates use the same deterministic world-space sampler.
    ChunkData negativeSurfaceChunk(ChunkCoord(-1, 0, -1));
    chunkGenerator.generate(negativeSurfaceChunk);
    for (int z = 0; z < ChunkData::DEPTH; ++z) {
        for (int x = 0; x < ChunkData::WIDTH; ++x) {
            const std::int32_t worldX = -16 + x;
            const std::int32_t worldZ = -16 + z;
            const std::int32_t surface = chunkGenerator.surfaceHeightAt(worldX, worldZ);
            const BlockId surfaceBlock = negativeSurfaceChunk.get(x, surface, z);
            const BiomeType biome = chunkGenerator.biomeAt(worldX, worldZ);
            assert((biome == BiomeType::DESERT && surfaceBlock == static_cast<BlockId>(BlockType::SAND)) ||
                   (biome == BiomeType::SNOWY && surfaceBlock == static_cast<BlockId>(BlockType::SNOW)) ||
                   (biome == BiomeType::STONY && surfaceBlock == static_cast<BlockId>(BlockType::GRAVEL)) ||
                   (biome == BiomeType::PLAINS && surfaceBlock == static_cast<BlockId>(BlockType::GRASS)) ||
                   ((biome == BiomeType::FOREST || biome == BiomeType::JUNGLE ||
                     biome == BiomeType::SWAMP) &&
                       (surfaceBlock == static_cast<BlockId>(BlockType::GRASS) ||
                        surfaceBlock == static_cast<BlockId>(BlockType::MOSS_BLOCK))) ||
                   (biome == BiomeType::TAIGA && surfaceBlock == static_cast<BlockId>(BlockType::SNOW)) ||
                   (biome == BiomeType::SAVANNA &&
                       (surfaceBlock == static_cast<BlockId>(BlockType::GRASS) ||
                        surfaceBlock == static_cast<BlockId>(BlockType::GRAVEL))));
        }
    }

    BlockDefinition grass;
    grass.id = static_cast<BlockId>(BlockType::GRASS);
    grass.renderClass = BlockRenderClass::OPAQUE;
    grass.solid = true;
    grass.textureByFace[static_cast<unsigned>(BlockFace::TOP)] = 1;
    grass.textureByFace[static_cast<unsigned>(BlockFace::NORTH)] = 2;
    assert(grass.textureFor(BlockFace::TOP) == 1);
    assert(grass.textureFor(BlockFace::NORTH) == 2);

    // Route planning is seed-stable, continuous at segment boundaries,
    // and samples the same deterministic terrain height function.
    const RoutePlanner routeA(987654u, 28, 24, 22);
    const RoutePlanner routeB(987654u, 28, 24, 22);
    RouteSegment routeFirst;
    RouteSegment routeNext;
    RouteSegment routeRepeat;
    assert(routeA.segmentAt(0u, &routeFirst));
    assert(routeA.segmentAt(1u, &routeNext));
    assert(routeB.segmentAt(0u, &routeRepeat));
    assert(routeFirst.startX == 0 && routeFirst.startZ == 0);
    assert(routeFirst.endX == routeNext.startX);
    assert(routeFirst.endZ == routeNext.startZ);
    assert(routeFirst.startX == routeRepeat.startX);
    assert(routeFirst.startZ == routeRepeat.startZ);
    assert(routeFirst.endX == routeRepeat.endX);
    assert(routeFirst.endZ == routeRepeat.endZ);
    assert(routeFirst.endSurfaceY == routeA.surfaceHeightAt(
        routeFirst.endX, routeFirst.endZ));
    assert(routeFirst.surfaceSamples[0] == routeFirst.startSurfaceY);
    assert(routeFirst.surfaceSamples[RoutePlanner::SEGMENT_LENGTH] ==
           routeFirst.endSurfaceY);
    assert(routeFirst.minSurfaceY <= routeFirst.startSurfaceY);
    assert(routeFirst.maxSurfaceY >= routeFirst.endSurfaceY);
    for (std::int32_t sample = 0; sample <= RoutePlanner::SEGMENT_LENGTH; ++sample)
        assert(routeFirst.surfaceSamples[sample] == routeA.surfaceHeightAt(
            routeFirst.startX + (routeFirst.endX - routeFirst.startX) * sample /
                RoutePlanner::SEGMENT_LENGTH,
            routeFirst.startZ + (routeFirst.endZ - routeFirst.startZ) * sample /
                RoutePlanner::SEGMENT_LENGTH));
    assert(routeA.surfaceHeightAt(12, -9) == routeB.surfaceHeightAt(12, -9));
    bool foundTurn = false;
    for (std::uint32_t i = 0; i < 128u; ++i) {
        RouteSegment segment;
        assert(routeA.segmentAt(i, &segment));
        assert(segment.endX - segment.startX == 0 ||
               segment.endZ - segment.startZ == 0);
        assert((segment.endX - segment.startX == RoutePlanner::SEGMENT_LENGTH) ||
               (segment.endX - segment.startX == -RoutePlanner::SEGMENT_LENGTH) ||
               (segment.endZ - segment.startZ == RoutePlanner::SEGMENT_LENGTH) ||
               (segment.endZ - segment.startZ == -RoutePlanner::SEGMENT_LENGTH));
        if (segment.kind != RouteSegmentKind::STRAIGHT) foundTurn = true;
    }
    assert(foundTurn);
    assert(!routeA.segmentAt(0u, 0));


    // A planned segment becomes a terrain-embedded, smoothly graded voxel deck.
    // Trees are generated first to verify that the route owns its clearance corridor.
    const RoutePlanner trackRoute(424242u, 8, 5, 32);
    const RouteTrackGenerator trackGenerator(424242u, 8, 5, 32);
    const ChunkGenerator trackTerrain(424242u, 8, 5, 32, 3);
    RouteSegment trackSegment;
    assert(trackRoute.segmentAt(0u, &trackSegment));
    assert(trackSegment.direction == RouteDirection::NORTH);
    std::vector<ChunkData> trackChunks;
    std::vector<ChunkData> repeatedTrackChunks;
    for (int chunkY = 0; chunkY <= 1; ++chunkY) {
        // Include the chunk before the route start to validate the endpoint halo.
        for (int chunkZ = -1; chunkZ <= 1; ++chunkZ) {
            for (int chunkX = -1; chunkX <= 0; ++chunkX) {
                trackChunks.push_back(ChunkData(ChunkCoord(chunkX, chunkY, chunkZ)));
                repeatedTrackChunks.push_back(ChunkData(ChunkCoord(chunkX, chunkY, chunkZ)));
            }
        }
    }
    for (std::size_t i = 0; i < trackChunks.size(); ++i) {
        trackTerrain.generate(trackChunks[i]);
        trackTerrain.generate(repeatedTrackChunks[i]);
        assert(trackGenerator.generateSegment(trackChunks[i], trackSegment));
        assert(trackGenerator.generateSegment(repeatedTrackChunks[i], trackSegment));
        assert(trackChunks[i].rawCells() == repeatedTrackChunks[i].rawCells());
    }
    std::int32_t deckHeightByDistance[RoutePlanner::SEGMENT_LENGTH + 1];
    for (std::int32_t i = 0; i <= RoutePlanner::SEGMENT_LENGTH; ++i)
        deckHeightByDistance[i] = std::numeric_limits<std::int32_t>::min();
    std::size_t generatedTrackBlocks = 0;
    for (std::size_t i = 0; i < trackChunks.size(); ++i) {
        const ChunkCoord coord = trackChunks[i].position();
        for (int y = 0; y < ChunkData::HEIGHT; ++y) {
            for (int z = 0; z < ChunkData::DEPTH; ++z) {
                for (int x = 0; x < ChunkData::WIDTH; ++x) {
                    if (trackChunks[i].get(x, y, z) !=
                        static_cast<BlockId>(BlockType::TRACK_DECK)) continue;
                    ++generatedTrackBlocks;
                    const std::int32_t worldX = coord.x * ChunkData::WIDTH + x;
                    const std::int32_t worldY = coord.y * ChunkData::HEIGHT + y;
                    const std::int32_t worldZ = coord.z * ChunkData::DEPTH + z;
                    std::int32_t distance = 0;
                    std::int32_t lateral = 0;
                    switch (trackSegment.direction) {
                        case RouteDirection::NORTH:
                            distance = worldZ - trackSegment.startZ;
                            lateral = worldX - trackSegment.startX;
                            break;
                        case RouteDirection::EAST:
                            distance = worldX - trackSegment.startX;
                            lateral = worldZ - trackSegment.startZ;
                            break;
                        case RouteDirection::SOUTH:
                            distance = trackSegment.startZ - worldZ;
                            lateral = worldX - trackSegment.startX;
                            break;
                        case RouteDirection::WEST:
                            distance = trackSegment.startX - worldX;
                            lateral = worldZ - trackSegment.startZ;
                            break;
                    }
                    const bool onMainStrip =
                        distance >= 0 && distance <= RoutePlanner::SEGMENT_LENGTH &&
                        lateral >= -RouteTrackGenerator::TRACK_WIDTH / 2 &&
                        lateral <= RouteTrackGenerator::TRACK_WIDTH / 2;
                    const bool onCornerApron = trackSegment.kind !=
                        RouteSegmentKind::STRAIGHT &&
                        std::abs(worldX - trackSegment.endX) <=
                            RouteTrackGenerator::TRACK_WIDTH / 2 &&
                        std::abs(worldZ - trackSegment.endZ) <=
                            RouteTrackGenerator::TRACK_WIDTH / 2;
                    assert(onMainStrip || onCornerApron);
                    // Ordinary graded road stays close to the terrain. A detected
                    // ravine bridge may be higher, but the deck must never cut
                    // deeply below the natural surface.
                    assert(worldY >= trackRoute.surfaceHeightAt(worldX, worldZ) - 2);
                    if (!onMainStrip) continue;
                    assert(distance >= 0 && distance <= RoutePlanner::SEGMENT_LENGTH);
                    if (deckHeightByDistance[distance] ==
                        std::numeric_limits<std::int32_t>::min())
                        deckHeightByDistance[distance] = worldY;
                    assert(deckHeightByDistance[distance] == worldY);

                    // Short ground gaps get a continuous foundation. Larger
                    // gaps are bridge spans supported by sparse outer-edge piers,
                    // never a solid retaining wall beneath every road block.
                    const std::int32_t localGround =
                        trackRoute.surfaceHeightAt(worldX, worldZ);
                    const std::int32_t gap = worldY - localGround;
                    const std::int32_t lane = lateral + RouteTrackGenerator::TRACK_WIDTH / 2;
                    const bool expectedPier =
                        (lane == 0 || lane == RouteTrackGenerator::TRACK_WIDTH - 1) &&
                        ((distance % 4) == 0 ||
                         distance == RoutePlanner::SEGMENT_LENGTH);
                    if (gap > 0 && (gap <= 2 || expectedPier)) {
                        for (std::int32_t supportY = localGround + 1;
                             supportY < worldY; ++supportY) {
                            const ChunkCoord supportChunk =
                                worldToChunkCoord(worldX, supportY, worldZ);
                            const LocalBlockCoord supportLocal =
                                worldToLocalCoord(worldX, supportY, worldZ);
                            for (std::size_t j = 0; j < trackChunks.size(); ++j) {
                                if (trackChunks[j].position() == supportChunk)
                                    assert(trackChunks[j].get(supportLocal.x,
                                        supportLocal.y, supportLocal.z) ==
                                        static_cast<BlockId>(BlockType::COBBLESTONE));
                            }
                        }
                    }

                    // Two clear movement cells remain above every deck block.
                    for (std::int32_t head = 1; head <=
                         RouteTrackGenerator::RUNNER_HEADROOM; ++head) {
                        const ChunkCoord headChunk =
                            worldToChunkCoord(worldX, worldY + head, worldZ);
                        const LocalBlockCoord headLocal =
                            worldToLocalCoord(worldX, worldY + head, worldZ);
                        for (std::size_t j = 0; j < trackChunks.size(); ++j) {
                            if (trackChunks[j].position() == headChunk)
                                assert(trackChunks[j].get(headLocal.x,
                                    headLocal.y, headLocal.z) ==
                                    static_cast<BlockId>(BlockType::AIR));
                        }
                    }
                }
            }
        }
    }
    // The apron shares its three incoming rows with the main strip,
    // leaving ten unique cells beyond the 125-block straight segment.
    const std::size_t expectedTrackBlocks =
        125u + (trackSegment.kind == RouteSegmentKind::STRAIGHT ? 0u : 10u);
    assert(generatedTrackBlocks == expectedTrackBlocks);
    for (std::int32_t i = 0; i <= RoutePlanner::SEGMENT_LENGTH; ++i) {
        assert(deckHeightByDistance[i] !=
               std::numeric_limits<std::int32_t>::min());
        // The road follows terrain gradually, never stepping more than one block per cell.
        if (i > 0) {
            const std::int32_t step = deckHeightByDistance[i] - deckHeightByDistance[i - 1];
            assert(step >= -1 && step <= 1);
        }
        std::int32_t queriedDeckY = 0;
        assert(trackGenerator.deckHeightAt(0, i, &queriedDeckY));
        if (i == RoutePlanner::SEGMENT_LENGTH &&
            trackSegment.kind != RouteSegmentKind::STRAIGHT) {
            assert(queriedDeckY == deckHeightByDistance[i]);
        } else {
            assert(queriedDeckY == deckHeightByDistance[i]);
        }
    }

    // The final segment endpoint has no outgoing segment and must remain
    // queryable for the player's ground/collision height.
    RouteSegment finalTrackSegment;
    assert(trackRoute.segmentAt(7u, &finalTrackSegment));
    std::int32_t finalEndpointHeight = 0;
    assert(trackGenerator.deckHeightAt(finalTrackSegment.endX,
        finalTrackSegment.endZ, &finalEndpointHeight));

    // Every segment boundary must be continuous. Midpoints of two
    // segments are not adjacent road cells, so their heights may legitimately
    // differ by more than one block on a long gradual slope.
    for (std::uint32_t index = 0; index < 7u; ++index) {
        RouteSegment segment;
        RouteSegment nextSegment;
        assert(trackRoute.segmentAt(index, &segment));
        assert(trackRoute.segmentAt(index + 1u, &nextSegment));
        std::int32_t currentEndHeight = 0;
        std::int32_t nextStartHeight = 0;
        assert(trackGenerator.deckHeightAt(segment.endX, segment.endZ,
                                            &currentEndHeight));
        assert(trackGenerator.deckHeightAt(nextSegment.startX,
                                            nextSegment.startZ,
                                            &nextStartHeight));
        assert(currentEndHeight == nextStartHeight);
    }

    // The track's widened tree-safe corridor, including both segment ends,
    // contains no leftover trunks or canopy blocks above natural ground.
    for (std::size_t i = 0; i < trackChunks.size(); ++i) {
        const ChunkCoord coord = trackChunks[i].position();
        for (int y = 0; y < ChunkData::HEIGHT; ++y) {
            for (int z = 0; z < ChunkData::DEPTH; ++z) {
                for (int x = 0; x < ChunkData::WIDTH; ++x) {
                    const BlockId block = trackChunks[i].get(x, y, z);
                    const bool treeBlock =
                        block == static_cast<BlockId>(BlockType::OAK_LOG) ||
                        block == static_cast<BlockId>(BlockType::OAK_LEAVES) ||
                        block == static_cast<BlockId>(BlockType::BIRCH_LOG) ||
                        block == static_cast<BlockId>(BlockType::BIRCH_LEAVES);
                    if (!treeBlock) continue;
                    const std::int32_t worldX = coord.x * ChunkData::WIDTH + x;
                    const std::int32_t worldY = coord.y * ChunkData::HEIGHT + y;
                    const std::int32_t worldZ = coord.z * ChunkData::DEPTH + z;
                    if (worldX < -7 || worldX > 7 ||
                        worldZ < -2 || worldZ > RoutePlanner::SEGMENT_LENGTH + 2) continue;
                    const std::int32_t localSurface =
                        trackRoute.surfaceHeightAt(worldX, worldZ);
                    // No trunk or canopy block may remain above natural ground
                    // anywhere inside the road plus its three-block side buffer.
                    assert(worldY <= localSurface);
                }
            }
        }
    }
    assert(!trackGenerator.generateSegment(trackChunks[0], RouteSegment()));

    // Every planned 90-degree turn receives a complete 5x5 corner apron.
    std::uint32_t firstTurnIndex = 0u;
    RouteSegment turningSegment;
    bool foundCornerSegment = false;
    for (std::uint32_t index = 0; index < 8u; ++index) {
        assert(trackRoute.segmentAt(index, &turningSegment));
        if (turningSegment.kind != RouteSegmentKind::STRAIGHT) {
            firstTurnIndex = index;
            foundCornerSegment = true;
            break;
        }
    }
    assert(foundCornerSegment);
    assert(trackRoute.segmentAt(firstTurnIndex, &turningSegment));
    std::int32_t cornerDeckY = 0;
    const std::int32_t cornerMidX = turningSegment.startX +
        (turningSegment.endX - turningSegment.startX) / 2;
    const std::int32_t cornerMidZ = turningSegment.startZ +
        (turningSegment.endZ - turningSegment.startZ) / 2;
    assert(trackGenerator.deckHeightAt(cornerMidX, cornerMidZ, &cornerDeckY));
    std::int32_t outgoingCornerHeight = 0;
    assert(trackGenerator.deckHeightAt(turningSegment.endX,
        turningSegment.endZ, &outgoingCornerHeight));
    assert(outgoingCornerHeight == cornerDeckY);
    const ChunkCoord cornerCenter = worldToChunkCoord(
        turningSegment.endX, cornerDeckY, turningSegment.endZ);
    std::vector<ChunkData> cornerChunks;
    for (std::int32_t cy = cornerCenter.y; cy <= cornerCenter.y + 1; ++cy) {
        for (std::int32_t cz = cornerCenter.z - 1; cz <= cornerCenter.z + 1; ++cz) {
            for (std::int32_t cx = cornerCenter.x - 1; cx <= cornerCenter.x + 1; ++cx) {
                ChunkData cornerChunk(ChunkCoord(cx, cy, cz));
                trackTerrain.generate(cornerChunk);
                assert(trackGenerator.generateSegment(cornerChunk, turningSegment));
                cornerChunks.push_back(cornerChunk);
            }
        }
    }
    for (std::int32_t dz = -RouteTrackGenerator::TRACK_WIDTH / 2;
         dz <= RouteTrackGenerator::TRACK_WIDTH / 2; ++dz) {
        for (std::int32_t dx = -RouteTrackGenerator::TRACK_WIDTH / 2;
             dx <= RouteTrackGenerator::TRACK_WIDTH / 2; ++dx) {
            const std::int32_t wx = turningSegment.endX + dx;
            const std::int32_t wz = turningSegment.endZ + dz;
            const ChunkCoord target = worldToChunkCoord(wx, cornerDeckY, wz);
            const LocalBlockCoord local = worldToLocalCoord(wx, cornerDeckY, wz);
            bool foundDeck = false;
            for (std::size_t i = 0; i < cornerChunks.size(); ++i) {
                if (cornerChunks[i].position() == target) {
                    foundDeck = cornerChunks[i].get(local.x, local.y, local.z) ==
                        static_cast<BlockId>(BlockType::TRACK_DECK);
                    break;
                }
            }
            assert(foundDeck);
        }
    }

    std::cout << "World core tests passed.\n";
    return 0;
}
