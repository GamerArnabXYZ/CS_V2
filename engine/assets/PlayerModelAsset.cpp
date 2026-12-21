#include "PlayerModelAsset.hpp"

#include <cstdio>

namespace {
void setPlayerAssetError(char* output, std::size_t capacity, const char* message) {
    if (!output || capacity == 0) return;
    std::snprintf(output, capacity, "%s", message ? message : "Player asset load failed");
}
}

PlayerModelAsset::PlayerModelAsset() : alphaMasked(false), alphaCutoff(0.5f) {}

void PlayerModelAsset::clear() {
    mesh.clear();
    skin.clear();
    alphaMasked = false;
    alphaCutoff = 0.5f;
}

bool loadPlayerModelAsset(const void* bytes, std::size_t byteCount,
                          PlayerModelAsset* asset, char* error,
                          std::size_t errorCapacity) {
    if (asset) asset->clear();
    setPlayerAssetError(error, errorCapacity, "");
    if (!asset) {
        setPlayerAssetError(error, errorCapacity, "Player asset output is required");
        return false;
    }

    GltfAssetSummary summary;
    if (!inspectGlb(bytes, byteCount, &summary, error, errorCapacity)) return false;
    if (summary.imageCount != 1 || summary.hasExternalImages ||
        summary.hasExternalBuffers || !summary.hasAlphaMask ||
        summary.hasAlphaBlend || summary.hasAlphaOpaque ||
        summary.hasMultipleAlphaCutoffs) {
        setPlayerAssetError(error, errorCapacity,
            "Player GLB must contain one embedded PNG image and alpha-mask materials only");
        return false;
    }
    if (summary.animationCount != 0 || summary.skinCount != 0) {
        setPlayerAssetError(error, errorCapacity,
            "Animated or skinned player models are not supported by this loader");
        return false;
    }

    if (!loadGlbStaticMesh(bytes, byteCount, &asset->mesh, error, errorCapacity)) {
        asset->clear();
        return false;
    }
    GltfEmbeddedImageData embedded;
    if (!loadGlbEmbeddedImage(bytes, byteCount, 0, &embedded, error, errorCapacity)) {
        asset->clear();
        return false;
    }
    if (embedded.mimeType != "image/png") {
        setPlayerAssetError(error, errorCapacity, "Player skin must be an embedded PNG image");
        asset->clear();
        return false;
    }
    if (!decodePngRgba(embedded.bytes.data(), embedded.bytes.size(),
                       &asset->skin, error, errorCapacity)) {
        asset->clear();
        return false;
    }
    asset->alphaMasked = true;
    asset->alphaCutoff = summary.alphaCutoff;
    return true;
}
