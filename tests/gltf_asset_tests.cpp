#include "engine/assets/GltfAsset.hpp"
#include "engine/assets/PlayerModelAsset.hpp"

#include <fstream>
#include <iterator>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

namespace {
int failures = 0;

void appendU32(std::vector<unsigned char>& bytes, std::uint32_t value) {
    bytes.push_back(static_cast<unsigned char>(value & 0xff));
    bytes.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
    bytes.push_back(static_cast<unsigned char>((value >> 16) & 0xff));
    bytes.push_back(static_cast<unsigned char>((value >> 24) & 0xff));
}

void appendFloat(std::vector<unsigned char>& bytes, float value) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    appendU32(bytes, bits);
}

std::vector<unsigned char> makeGlb(const std::string& json,
                                   const std::vector<unsigned char>& binary = std::vector<unsigned char>()) {
    std::string paddedJson = json;
    while ((paddedJson.size() & 3u) != 0u) paddedJson.push_back(' ');
    std::vector<unsigned char> paddedBinary = binary;
    while ((paddedBinary.size() & 3u) != 0u) paddedBinary.push_back(0);
    const std::uint32_t jsonChunk = static_cast<std::uint32_t>(paddedJson.size());
    const std::uint32_t binChunk = static_cast<std::uint32_t>(paddedBinary.size());
    const std::uint32_t total = 12u + 8u + jsonChunk + (binChunk ? 8u + binChunk : 0u);
    std::vector<unsigned char> bytes;
    appendU32(bytes, 0x46546c67u);
    appendU32(bytes, 2u);
    appendU32(bytes, total);
    appendU32(bytes, jsonChunk);
    appendU32(bytes, 0x4e4f534au);
    bytes.insert(bytes.end(), paddedJson.begin(), paddedJson.end());
    if (binChunk) {
        appendU32(bytes, binChunk);
        appendU32(bytes, 0x004e4942u);
        bytes.insert(bytes.end(), paddedBinary.begin(), paddedBinary.end());
    }
    return bytes;
}

void check(bool condition, const char* message) {
    if (condition) std::cout << "[PASS] " << message << "\n";
    else { std::cerr << "[FAIL] " << message << "\n"; ++failures; }
}

void testGltfInspection() {
    const std::string json =
        "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,"
        "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"name\":\"Root\"}]}";
    const std::vector<unsigned char> valid = makeGlb(json);
    GltfAssetSummary summary;
    char error[128] = {};
    check(inspectGlb(valid.data(), valid.size(), &summary, error, sizeof(error)) &&
          summary.nodeCount == 1 && summary.meshCount == 0 && error[0] == '\0',
          "GLB 2.0 metadata parses and validates");

    const std::string mixedMaterials =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"materials\":[{\"alphaMode\":\"MASK\"},{\"alphaMode\":\"BLEND\"}]}";
    const std::vector<unsigned char> mixed = makeGlb(mixedMaterials);
    check(inspectGlb(mixed.data(), mixed.size(), &summary, error, sizeof(error)) &&
          summary.hasAlphaMask && summary.hasAlphaBlend,
          "GLB inspection detects mixed MASK and BLEND materials");

    const unsigned char invalid[] = {'n', 'o', 'p', 'e'};
    check(!inspectGlb(invalid, sizeof(invalid), &summary, error, sizeof(error)) &&
          error[0] != '\0', "Truncated/non-GLB input is rejected with a diagnostic");
    check(!inspectGlb(nullptr, 0, &summary, error, sizeof(error)),
          "Null input is rejected safely");
}

void testStaticTriangleExtraction() {
    std::vector<unsigned char> binary;
    const float values[] = {0.0f,0.0f,0.0f, 1.0f,0.0f,0.0f, 0.0f,1.0f,0.0f};
    for (std::size_t i = 0; i < sizeof(values)/sizeof(values[0]); ++i)
        appendFloat(binary, values[i]);
    const std::string json =
        "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,"
        "\"scenes\":[{\"nodes\":[0]}],"
        "\"nodes\":[{\"mesh\":0,\"translation\":[2,0,0]}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0}}]}],"
        "\"buffers\":[{\"byteLength\":36}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":36}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,"
        "\"type\":\"VEC3\",\"min\":[0,0,0],\"max\":[1,1,0]}]}";
    const std::vector<unsigned char> glb = makeGlb(json, binary);
    GltfStaticMeshData mesh;
    char error[160] = {};
    const bool loaded = loadGlbStaticMesh(glb.data(), glb.size(), &mesh, error, sizeof(error));
    if (!loaded) std::cerr << "[INFO] GLB extraction diagnostic: " << error << "\n";
    check(loaded, "Embedded GLB triangle geometry loads");
    check(mesh.vertices.size() == 3 && mesh.indices.size() == 3 &&
          mesh.primitives.size() == 1, "Triangle geometry produces one primitive range");
    check(mesh.vertices.size() == 3 && mesh.vertices[0].position[0] > 1.99f &&
          mesh.vertices[0].position[0] < 2.01f,
          "Node translation is applied to extracted vertex positions");
    check(mesh.vertices.size() == 3 && mesh.vertices[0].normal[1] == 1.0f,
          "Missing normals receive a safe default");
}

void testEmbeddedImageExtraction() {
    const std::vector<unsigned char> png = {0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a};
    const std::string json =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"images\":[{\"bufferView\":0,\"mimeType\":\"image/png\"}],"
        "\"buffers\":[{\"byteLength\":8}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":8}]}";
    const std::vector<unsigned char> glb = makeGlb(json, png);
    GltfEmbeddedImageData image;
    char error[160] = {};
    const bool loaded = loadGlbEmbeddedImage(glb.data(), glb.size(), 0, &image, error, sizeof(error));
    check(loaded && image.mimeType == "image/png" && image.bytes == png,
          "Embedded PNG image bytes and MIME type are extracted exactly");
    check(!loadGlbEmbeddedImage(glb.data(), glb.size(), 1, &image, error, sizeof(error)) &&
          image.bytes.empty(), "Out-of-range image index is rejected and output cleared");
}

void testLegacyTexturedPlayerModels() {
    const char* names[] = {"steve.glb", "alex.glb"};
    for (std::size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
        const std::string path = std::string(CRAFTSPRINT_SOURCE_DIR) +
                                 "/assets/player/" + names[i];
        std::ifstream input(path.c_str(), std::ios::binary);
        const std::vector<unsigned char> bytes(
            (std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
        check(!bytes.empty(), "Legacy player GLB fixture opens");
        PlayerModelAsset asset;
        char error[192] = {};
        const bool loaded = !bytes.empty() &&
            loadPlayerModelAsset(bytes.data(), bytes.size(), &asset, error, sizeof(error));
        if (!loaded) std::cerr << "[INFO] Player asset load: " << names[i]
                               << ": " << error << "\n";
        check(loaded, "Legacy player GLB loads as textured CPU asset");
        check(asset.mesh.vertices.size() > 0 && asset.mesh.indices.size() > 0 &&
              asset.mesh.primitives.size() == 12,
              "Legacy player retains all twelve mesh primitives");
        check(asset.skin.width == 64 && asset.skin.height == 64 &&
              asset.skin.pixels.size() == 64u * 64u * 4u,
              "Legacy player skin decodes to RGBA8");
        check(asset.alphaMasked, "Legacy player alpha-mask material is preserved");
    }
}
} // namespace

int main() {
    testGltfInspection();
    testStaticTriangleExtraction();
    testEmbeddedImageExtraction();
    testLegacyTexturedPlayerModels();
    return failures == 0 ? 0 : 1;
}
