#include "../engine/world/BlockTextureLibrary.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

static std::vector<unsigned char> readAsset(const char* relativePath) {
    const std::string path = std::string(CRAFTSPRINT_SOURCE_DIR) + "/" + relativePath;
    std::ifstream input(path.c_str(), std::ios::binary);
    return std::vector<unsigned char>((std::istreambuf_iterator<char>(input)),
                                      std::istreambuf_iterator<char>());
}

int main() {
    struct TextureCase { BlockTextureId id; const char* path; };
    const TextureCase cases[] = {
        {BlockTextureId::GRASS_TOP, "assets/blocks/textures/grass.png"},
        {BlockTextureId::GRASS_SIDE, "assets/blocks/textures/grass_side.png"},
        {BlockTextureId::DIRT, "assets/blocks/textures/dirt.png"},
        {BlockTextureId::STONE, "assets/blocks/textures/stone.png"},
        {BlockTextureId::OAK_LOG_SIDE, "assets/blocks/textures/log_oak.png"},
        {BlockTextureId::OAK_LOG_END, "assets/blocks/textures/log_oak_top.png"},
        {BlockTextureId::TNT_SIDE, "assets/blocks/textures/tnt_side.png"},
        {BlockTextureId::TNT_TOP, "assets/blocks/textures/tnt_top.png"}
    };

    BlockTextureLibrary library;
    char error[256] = {};
    for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const std::vector<unsigned char> bytes = readAsset(cases[i].path);
        assert(!bytes.empty());
        assert(library.load(cases[i].id, bytes.data(), bytes.size(), error, sizeof(error)));
        const DecodedImageRGBA* image = library.get(cases[i].id);
        assert(image != 0);
        assert(image->width == 16 && image->height == 16);
        assert(image->pixels.size() == 16u * 16u * 4u);
    }

    assert(library.isReady(BlockTextureId::TNT_TOP));
    assert(BlockMaterialRegistry::texture(static_cast<BlockId>(BlockType::TNT),
                                          BlockFace::TOP) == BlockTextureId::TNT_TOP);
    assert(BlockMaterialRegistry::texture(static_cast<BlockId>(BlockType::TNT),
                                          BlockFace::BOTTOM) == BlockTextureId::TNT_SIDE);

    const unsigned char invalid[] = {0, 1, 2, 3};
    assert(!library.load(BlockTextureId::STONE, invalid, sizeof(invalid), error, sizeof(error)));
    assert(library.isReady(BlockTextureId::STONE)); // failed replacement preserves last good image

    library.clear();
    for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        assert(!library.isReady(cases[i].id));

    std::cout << "Block texture library tests passed.\n";
    return 0;
}
