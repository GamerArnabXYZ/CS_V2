#include "engine/assets/GltfAnimation.hpp"

#include <cstdint>
#include <cstring>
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
void f32(std::vector<unsigned char>& out, float v) {
    std::uint32_t bits = 0; std::memcpy(&bits, &v, sizeof(bits)); u32(out, bits);
}
std::vector<unsigned char> makeGlb(const std::string& json, const std::vector<unsigned char>& bin) {
    std::string j = json; while (j.size() % 4) j.push_back(' ');
    std::vector<unsigned char> b = bin; while (b.size() % 4) b.push_back(0);
    std::vector<unsigned char> out;
    u32(out, 0x46546c67u); u32(out, 2); u32(out, 12 + 8 + j.size() + 8 + b.size());
    u32(out, static_cast<std::uint32_t>(j.size())); u32(out, 0x4e4f534au);
    out.insert(out.end(), j.begin(), j.end());
    u32(out, static_cast<std::uint32_t>(b.size())); u32(out, 0x004e4942u);
    out.insert(out.end(), b.begin(), b.end());
    return out;
}
void check(bool ok, const char* message) {
    if (ok) std::cout << "[PASS] " << message << "\n";
    else { std::cerr << "[FAIL] " << message << "\n"; ++failures; }
}
}

int main() {
    std::vector<unsigned char> bin;
    f32(bin, 0.0f); f32(bin, 0.5f); // keyframe times
    for (int i = 0; i < 6; ++i) f32(bin, static_cast<float>(i)); // two VEC3 outputs
    const std::string json =
        "{\"asset\":{\"version\":\"2.0\"},"
        "\"nodes\":[{\"name\":\"Root\"}],"
        "\"buffers\":[{\"byteLength\":32}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteOffset\":0,\"byteLength\":8},"
                            "{\"buffer\":0,\"byteOffset\":8,\"byteLength\":24}],"
        "\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\",\"min\":[0],\"max\":[0.5]},"
                         "{\"bufferView\":1,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"}],"
        "\"animations\":[{\"name\":\"player.idle.1\","
          "\"samplers\":[{\"input\":0,\"output\":1,\"interpolation\":\"LINEAR\"}],"
          "\"channels\":[{\"sampler\":0,\"target\":{\"node\":0,\"path\":\"translation\"}}]}]}";
    const std::vector<unsigned char> glb = makeGlb(json, bin);
    GltfAnimationMetadata metadata;
    char error[192] = {};
    const bool loaded = inspectGlbAnimations(glb.data(), glb.size(), &metadata, error, sizeof(error));
    if (!loaded) std::cerr << "[INFO] " << error << "\n";
    check(loaded, "Animation metadata parses from embedded GLB");
    check(metadata.clips.size() == 1 && metadata.clips[0].name == "player.idle.1",
          "Dotted Blockbench animation clip names are preserved");
    check(metadata.clips.size() == 1 && metadata.clips[0].durationSeconds > 0.49f &&
          metadata.clips[0].durationSeconds < 0.51f,
          "Clip duration is derived from the final input keyframe");
    check(metadata.clips.size() == 1 && metadata.clips[0].channels.size() == 1 &&
          metadata.clips[0].channels[0].targetNodeName == "Root" &&
          metadata.clips[0].channels[0].keyframeCount == 2,
          "Channel target and keyframe metadata are retained");
    check(metadata.clips.size() == 1 &&
          metadata.clips[0].channels[0].path == GltfAnimationPath::TRANSLATION &&
          metadata.clips[0].channels[0].interpolation == GltfAnimationInterpolation::LINEAR,
          "Translation path and interpolation are identified");
    check(metadata.clips.size() == 1 && metadata.clips[0].channels[0].componentsPerKeyframe == 3 &&
          metadata.clips[0].channels[0].keyframeTimes.size() == 2 &&
          metadata.clips[0].channels[0].outputValues.size() == 6 &&
          metadata.clips[0].channels[0].outputValues[5] == 5.0f,
          "Animation keyframe times and vector output values are decoded");
    check(!inspectGlbAnimations(nullptr, 0, &metadata, error, sizeof(error)) &&
          metadata.clips.empty(), "Invalid input fails safely and clears output");

    std::vector<unsigned char> duplicateTimes = bin;
    f32(duplicateTimes, 0.0f); // overwrite second timestamp below
    duplicateTimes[4] = 0; duplicateTimes[5] = 0; duplicateTimes[6] = 0; duplicateTimes[7] = 0;
    const std::vector<unsigned char> duplicateGlb = makeGlb(json, duplicateTimes);
    check(!inspectGlbAnimations(duplicateGlb.data(), duplicateGlb.size(), &metadata, error, sizeof(error)) &&
          metadata.clips.empty(), "Duplicate animation timestamps are rejected");

    const std::string invalidTimeTypeJson =
        "{\\"asset\\":{\\"version\\":\\"2.0\\"},"
        "\\"nodes\\":[{\\"name\\":\\"Root\\"}],"
        "\\"buffers\\":[{\\"byteLength\\":32}],"
        "\\"bufferViews\\":[{\\"buffer\\":0,\\"byteOffset\\":0,\\"byteLength\\":8},"
                              "{\\"buffer\\":0,\\"byteOffset\\":8,\\"byteLength\\":24}],"
        "\\"accessors\\":[{\\"bufferView\\":0,\\"componentType\\":5126,\\"count\\":1,\\"type\\":\\"VEC2\\"},"
                         "{\\"bufferView\\":1,\\"componentType\\":5126,\\"count\\":2,\\"type\\":\\"VEC3\\"}],"
        "\\"animations\\":[{\\"name\\":\\"bad-time-input\\","
          "\\"samplers\\":[{\\"input\\":0,\\"output\\":1}],"
          "\\"channels\\":[{\\"sampler\\":0,\\"target\\":{\\"node\\":0,\\"path\\":\\"translation\\"}}]}]}";
    const std::vector<unsigned char> invalidTimeGlb = makeGlb(invalidTimeTypeJson, bin);
    check(!inspectGlbAnimations(invalidTimeGlb.data(), invalidTimeGlb.size(), &metadata, error, sizeof(error)) &&
          metadata.clips.empty(), "Non-scalar animation timestamp accessors are rejected");
    return failures == 0 ? 0 : 1;
}
