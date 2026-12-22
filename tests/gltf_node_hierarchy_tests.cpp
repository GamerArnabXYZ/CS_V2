#include "engine/assets/GltfNodeHierarchy.hpp"

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
int failures = 0;
void u32(std::vector<unsigned char>& out, std::uint32_t v) {
    out.push_back(static_cast<unsigned char>(v));
    out.push_back(static_cast<unsigned char>(v >> 8));
    out.push_back(static_cast<unsigned char>(v >> 16));
    out.push_back(static_cast<unsigned char>(v >> 24));
}
std::vector<unsigned char> makeGlb(const std::string& json) {
    std::string j = json;
    while (j.size() % 4) j.push_back(' ');
    std::vector<unsigned char> out;
    u32(out, 0x46546c67u); u32(out, 2);
    u32(out, static_cast<std::uint32_t>(20 + j.size()));
    u32(out, static_cast<std::uint32_t>(j.size())); u32(out, 0x4e4f534au);
    out.insert(out.end(), j.begin(), j.end());
    return out;
}
void check(bool ok, const char* message) {
    if (ok) std::cout << "[PASS] " << message << "\n";
    else { std::cerr << "[FAIL] " << message << "\n"; ++failures; }
}
bool loadsMeshReference(const char* encodedIndex) {
    const std::string json =
        std::string("{\"asset\":{\"version\":\"2.0\"},") +
        "\"meshes\":[{}],\"nodes\":[{\"mesh\":" + encodedIndex +
        "}],\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";
    const std::vector<unsigned char> glb = makeGlb(json);
    GltfNodeHierarchy hierarchy;
    char error[192] = {};
    return extractGlbNodeHierarchy(glb.data(), glb.size(), &hierarchy, error, sizeof(error));
}
}

int main() {
    const std::string json =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"nodes\":["
          "{\"name\":\"PlayerRoot\",\"translation\":[1,2,3],\"children\":[1]},"
          "{\"name\":\"Body\",\"translation\":[0,1,0],\"scale\":[2,2,2]}],"
        "\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";
    const std::vector<unsigned char> glb = makeGlb(json);
    GltfNodeHierarchy hierarchy;
    char error[192] = {};
    const bool loaded = extractGlbNodeHierarchy(glb.data(), glb.size(), &hierarchy, error, sizeof(error));
    if (!loaded) std::cerr << "[INFO] " << error << "\n";
    check(loaded, "Node hierarchy parses from a minimal GLB");
    check(hierarchy.nodes.size() == 2, "All model nodes are retained");
    check(hierarchy.nodes.size() == 2 &&
          hierarchy.nodes[0].name == "PlayerRoot" &&
          hierarchy.nodes[0].children.size() == 1 &&
          hierarchy.nodes[0].children[0] == 1 &&
          hierarchy.nodes[1].parentIndex == 0,
          "Parent-child relationships and node names are preserved");
    check(hierarchy.nodes.size() == 2 &&
          hierarchy.nodes[0].localTransform[12] == 1.0f &&
          hierarchy.nodes[0].localTransform[13] == 2.0f &&
          hierarchy.nodes[1].localTransform[13] == 1.0f &&
          hierarchy.nodes[1].localTransform[0] == 2.0f,
          "Local translation and scale matrices are extracted without world baking");
    check(!extractGlbNodeHierarchy(nullptr, 0, &hierarchy, error, sizeof(error)) &&
          hierarchy.nodes.empty(), "Invalid input fails safely and clears output");

    check(loadsMeshReference("0"), "Valid integer mesh index is preserved");
    check(!loadsMeshReference("00"), "Leading-zero mesh index is rejected");
    check(!loadsMeshReference("2147483648"), "Mesh index above cgltf integer range is rejected before parsing");
    check(!loadsMeshReference("-1"), "Negative mesh index is rejected");
    check(!loadsMeshReference("0.5"), "Fractional mesh index is rejected instead of truncated");
    check(!loadsMeshReference("1"), "Out-of-range mesh index is rejected");
    const std::vector<unsigned char> escapedValid = makeGlb(
        "{\\"asset\\":{\\"version\\":\\"2.0\\"},\\"meshes\\":[{}],\\"nodes\\":[{\\"m\\\\u0065sh\\":0}],\\"scenes\\":[{\\"nodes\\":[0]}],\\"scene\\":0}");
    check(extractGlbNodeHierarchy(escapedValid.data(), escapedValid.size(), &hierarchy, error, sizeof(error)) &&
          hierarchy.nodes.size() == 1 && hierarchy.nodes[0].meshIndex == 0,
          "Escaped JSON spelling of mesh is decoded and validated");
    const std::vector<unsigned char> escapedOutOfRange = makeGlb(
        "{\\"asset\\":{\\"version\\":\\"2.0\\"},\\"meshes\\":[{}],\\"nodes\\":[{\\"m\\\\u0065sh\\":1}],\\"scenes\\":[{\\"nodes\\":[0]}],\\"scene\\":0}");
    check(!extractGlbNodeHierarchy(escapedOutOfRange.data(), escapedOutOfRange.size(), &hierarchy, error, sizeof(error)),
          "Escaped mesh key cannot bypass out-of-range validation");
    std::string deeplyNested = "{\\"asset\\":{\\"version\\":\\"2.0\\"},\\"nodes\\":[],\\"extras\\":";
    for (int depth = 0; depth < 80; ++depth) deeplyNested += "[";
    deeplyNested += "0";
    for (int depth = 0; depth < 80; ++depth) deeplyNested += "]";
    deeplyNested += "}";
    const std::vector<unsigned char> deepGlb = makeGlb(deeplyNested);
    check(!extractGlbNodeHierarchy(deepGlb.data(), deepGlb.size(), &hierarchy, error, sizeof(error)),
          "Excessive JSON nesting is rejected without recursive stack exhaustion");
    check(!loadsMeshReference("999999999999999999999999999999999999"),
          "Mesh index integer overflow is rejected");

    return failures == 0 ? 0 : 1;
}
