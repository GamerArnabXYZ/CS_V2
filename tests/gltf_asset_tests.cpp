#include "engine/assets/GltfAsset.hpp"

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

std::vector<unsigned char> makeGlb(const std::string& json) {
    std::string padded = json;
    while ((padded.size() & 3u) != 0u) padded.push_back(' ');
    std::vector<unsigned char> bytes;
    const std::uint32_t total = static_cast<std::uint32_t>(12 + 8 + padded.size());
    appendU32(bytes, 0x46546c67u);
    appendU32(bytes, 2u);
    appendU32(bytes, total);
    appendU32(bytes, static_cast<std::uint32_t>(padded.size()));
    appendU32(bytes, 0x4e4f534au);
    bytes.insert(bytes.end(), padded.begin(), padded.end());
    return bytes;
}

void testGltfInspection() {
    const std::string validJson =
        "{\"asset\":{\"version\":\"2.0\"},\"scene\":0,"
        "\"scenes\":[{\"nodes\":[0]}],\"nodes\":[{\"name\":\"Root\"}]}";
    const std::vector<unsigned char> valid = makeGlb(validJson);
    GltfAssetSummary summary;
    char error[128] = {};
    const bool parsed = inspectGlb(valid.data(), valid.size(), &summary, error, sizeof(error));
    if (parsed && summary.nodeCount == 1 && summary.meshCount == 0 &&
        summary.animationCount == 0 && error[0] == '\0') {
        std::cout << "[PASS] GLB 2.0 metadata parses and validates\n";
    } else {
        std::cerr << "[FAIL] GLB 2.0 metadata parses and validates: " << error << "\n";
        ++failures;
    }

    const unsigned char invalid[] = {'n', 'o', 'p', 'e'};
    if (!inspectGlb(invalid, sizeof(invalid), &summary, error, sizeof(error)) &&
        error[0] != '\0') {
        std::cout << "[PASS] Truncated/non-GLB input is rejected with a diagnostic\n";
    } else {
        std::cerr << "[FAIL] Truncated/non-GLB input is rejected with a diagnostic\n";
        ++failures;
    }

    if (!inspectGlb(nullptr, 0, &summary, error, sizeof(error))) {
        std::cout << "[PASS] Null input is rejected safely\n";
    } else {
        std::cerr << "[FAIL] Null input is rejected safely\n";
        ++failures;
    }
}
} // namespace

int main() {
    testGltfInspection();
    return failures == 0 ? 0 : 1;
}
