#include "../engine/world/BlockTextureLibrary.hpp"
#include <cassert>
#include <cstdint>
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

static void appendU32BE(std::vector<unsigned char>& out, std::uint32_t value) {
    out.push_back(static_cast<unsigned char>((value >> 24) & 0xff));
    out.push_back(static_cast<unsigned char>((value >> 16) & 0xff));
    out.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
    out.push_back(static_cast<unsigned char>(value & 0xff));
}

static std::uint32_t crc32(const unsigned char* data, std::size_t size) {
    std::uint32_t crc = 0xffffffffu;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return crc ^ 0xffffffffu;
}

static void appendChunk(std::vector<unsigned char>& png, const char type[4],
                        const std::vector<unsigned char>& data) {
    appendU32BE(png, static_cast<std::uint32_t>(data.size()));
    const std::size_t crcStart = png.size();
    for (int i = 0; i < 4; ++i) png.push_back(static_cast<unsigned char>(type[i]));
    png.insert(png.end(), data.begin(), data.end());
    appendU32BE(png, crc32(png.data() + crcStart, png.size() - crcStart));
}

// Build a valid 32x32 RGBA PNG without external test dependencies.
static std::vector<unsigned char> make32x32Png() {
    std::vector<unsigned char> png;
    const unsigned char signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
    png.insert(png.end(), signature, signature + sizeof(signature));

    std::vector<unsigned char> ihdr;
    appendU32BE(ihdr, 32);
    appendU32BE(ihdr, 32);
    ihdr.push_back(8); ihdr.push_back(6);
    ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    appendChunk(png, "IHDR", ihdr);

    std::vector<unsigned char> raw;
    raw.reserve(32u * (1u + 32u * 4u));
    for (unsigned int y = 0; y < 32; ++y) {
        raw.push_back(0); // PNG filter: None
        for (unsigned int x = 0; x < 32; ++x) {
            raw.push_back(static_cast<unsigned char>(x * 7));
            raw.push_back(static_cast<unsigned char>(y * 7));
            raw.push_back(127);
            raw.push_back(255);
        }
    }

    std::vector<unsigned char> zlib;
    zlib.push_back(0x78); zlib.push_back(0x01); // Deflate, no compression
    std::size_t offset = 0;
    while (offset < raw.size()) {
        const std::size_t count = (raw.size() - offset > 65535u)
            ? 65535u : raw.size() - offset;
        const bool finalBlock = offset + count == raw.size();
        zlib.push_back(finalBlock ? 1 : 0); // Stored block, byte aligned
        const std::uint16_t len = static_cast<std::uint16_t>(count);
        const std::uint16_t nlen = static_cast<std::uint16_t>(~len);
        zlib.push_back(static_cast<unsigned char>(len & 0xff));
        zlib.push_back(static_cast<unsigned char>((len >> 8) & 0xff));
        zlib.push_back(static_cast<unsigned char>(nlen & 0xff));
        zlib.push_back(static_cast<unsigned char>((nlen >> 8) & 0xff));
        zlib.insert(zlib.end(), raw.begin() + offset, raw.begin() + offset + count);
        offset += count;
    }

    std::uint32_t a = 1, b = 0;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        a = (a + raw[i]) % 65521u;
        b = (b + a) % 65521u;
    }
    appendU32BE(zlib, (b << 16) | a);
    appendChunk(png, "IDAT", zlib);
    appendChunk(png, "IEND", std::vector<unsigned char>());
    return png;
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
        {BlockTextureId::TNT_TOP, "assets/blocks/textures/tnt_top.png"},
        {BlockTextureId::OAK_LEAVES, "assets/blocks/textures/leaves_oak_opaque.png"},
        {BlockTextureId::BIRCH_LOG_SIDE, "assets/blocks/textures/log_birch.png"},
        {BlockTextureId::BIRCH_LOG_END, "assets/blocks/textures/log_birch_top.png"},
        {BlockTextureId::BIRCH_LEAVES, "assets/blocks/textures/leaves_birch_opaque.png"},
        {BlockTextureId::GRAVEL, "assets/blocks/textures/gravel.png"},
        {BlockTextureId::SAND, "assets/blocks/textures/sand.png"}
    };

    BlockTextureLibrary library;
    char error[256] = {};
    for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        const std::vector<unsigned char> bytes = readAsset(cases[i].path);
        assert(!bytes.empty());
        const bool loaded = library.load(cases[i].id, bytes.data(), bytes.size(), error, sizeof(error));
        assert(loaded);
        if (!loaded) return 1;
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

    const DecodedImageRGBA* stoneBefore = library.get(BlockTextureId::STONE);
    assert(stoneBefore != 0);
    const std::vector<unsigned char> originalStonePixels = stoneBefore->pixels;
    const std::vector<unsigned char> wrongSize = make32x32Png();
    const bool rejectedWrongSize = !library.load(
        BlockTextureId::STONE, wrongSize.data(), wrongSize.size(), error, sizeof(error));
    assert(rejectedWrongSize);
    if (!rejectedWrongSize) return 1;
    const DecodedImageRGBA* stoneAfter = library.get(BlockTextureId::STONE);
    assert(stoneAfter != 0);
    assert(stoneAfter->width == 16 && stoneAfter->height == 16);
    assert(stoneAfter->pixels == originalStonePixels);

    const unsigned char invalid[] = {0, 1, 2, 3};
    const bool rejectedInvalid = !library.load(
        BlockTextureId::STONE, invalid, sizeof(invalid), error, sizeof(error));
    assert(rejectedInvalid);
    if (!rejectedInvalid) return 1;
    assert(library.isReady(BlockTextureId::STONE));
    assert(library.get(BlockTextureId::STONE)->pixels == originalStonePixels);

    // A vertical strip is split into independent square frames before atlas upload.
    const std::vector<unsigned char> stripPng = make32x32Png();
    assert(library.loadFrameStrip(BlockTextureId::WATER_FLOW, stripPng.data(),
                                  stripPng.size(), 32, 16, error, sizeof(error)));
    assert(library.isReady(BlockTextureId::WATER_FLOW));
    assert(library.frameCount(BlockTextureId::WATER_FLOW) == 2);
    const DecodedImageRGBA* firstFrame =
        library.getFrame(BlockTextureId::WATER_FLOW, 0);
    const DecodedImageRGBA* secondFrame =
        library.getFrame(BlockTextureId::WATER_FLOW, 1);
    assert(firstFrame != 0 && secondFrame != 0);
    assert(firstFrame->width == 32 && firstFrame->height == 16);
    assert(secondFrame->width == 32 && secondFrame->height == 16);
    assert(firstFrame->pixels[4] != secondFrame->pixels[4]);
    assert(library.getFrame(BlockTextureId::WATER_FLOW, 2) == 0);

    const bool rejectedBadStrip = !library.loadFrameStrip(
        BlockTextureId::WATER_STILL, stripPng.data(), stripPng.size(),
        16, 16, error, sizeof(error));
    assert(rejectedBadStrip);
    assert(!library.isReady(BlockTextureId::WATER_STILL));

    library.clear();
    for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        assert(!library.isReady(cases[i].id));
    assert(!library.isReady(BlockTextureId::WATER_FLOW));

    std::cout << "Block texture library tests passed.\n";
    return 0;
}
