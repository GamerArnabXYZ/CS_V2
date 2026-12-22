#include "PlayerModelRuntime.hpp"

#include <algorithm>
#include <cstdio>

PlayerModelRuntime::PlayerModelRuntime() : hasAsset(false), hasExternalSkin(false) {}

bool PlayerModelRuntime::load(const void* bytes, std::size_t byteCount,
                              char* error, std::size_t errorCapacity) {
    PlayerModelAsset candidate;
    if (!loadPlayerModelAsset(bytes, byteCount, &candidate, error, errorCapacity)) {
        hasAsset = false;
        asset.clear();
        renderer.invalidateContext();
        return false;
    }
    if (candidate.mesh.vertices.empty()) {
        if (error && errorCapacity)
            std::snprintf(error, errorCapacity, "%s", "Player model contains no vertices");
        return false;
    }
    float minX = candidate.mesh.vertices[0].position[0], maxX = minX;
    float minY = candidate.mesh.vertices[0].position[1], maxY = minY;
    float minZ = candidate.mesh.vertices[0].position[2], maxZ = minZ;
    for (std::size_t i = 1; i < candidate.mesh.vertices.size(); ++i) {
        const GltfStaticVertex& v = candidate.mesh.vertices[i];
        minX = std::min(minX, v.position[0]); maxX = std::max(maxX, v.position[0]);
        minY = std::min(minY, v.position[1]); maxY = std::max(maxY, v.position[1]);
        minZ = std::min(minZ, v.position[2]); maxZ = std::max(maxZ, v.position[2]);
    }
    const float height = maxY - minY;
    if (!(height > 0.0001f)) {
        if (error && errorCapacity) std::snprintf(error, errorCapacity, "%s", "Player model has zero height");
        return false;
    }
    const float normalization = 1.6f / height;
    const float centerX = (minX + maxX) * 0.5f;
    const float centerZ = (minZ + maxZ) * 0.5f;
    for (std::size_t i = 0; i < candidate.mesh.vertices.size(); ++i) {
        GltfStaticVertex& v = candidate.mesh.vertices[i];
        v.position[0] = (v.position[0] - centerX) * normalization;
        v.position[1] = (v.position[1] - minY) * normalization;
        v.position[2] = (v.position[2] - centerZ) * normalization;
    }
    if (hasExternalSkin &&
        !copyCompatibleTextureOverride(externalSkin, &candidate.skin)) {
        hasExternalSkin = false;
        externalSkin.clear();
    }
    asset = candidate;
    hasAsset = true;
    if (renderer.isReady()) return renderer.upload(asset, error, errorCapacity);
    return true;
}

bool PlayerModelRuntime::setSkinTexturePng(const unsigned char* bytes,
                                           std::size_t byteCount,
                                           char* error, std::size_t errorCapacity) {
    if (!hasAsset) {
        if (error && errorCapacity)
            std::snprintf(error, errorCapacity, "%s", "Load the player model before its skin texture");
        return false;
    }
    TextureAsset candidate;
    if (!loadExternalPngTexture(bytes, byteCount, asset.skin.width, asset.skin.height,
                                &candidate, error, errorCapacity)) return false;
    if (renderer.isReady() &&
        !renderer.replaceTexture(candidate.image, error, errorCapacity)) return false;
    asset.skin = candidate.image;
    externalSkin = candidate.image;
    hasExternalSkin = true;
    return true;
}

void PlayerModelRuntime::surfaceCreated() {
    renderer.initialize();
    if (hasAsset) {
        char error[256] = {};
        if (!renderer.upload(asset, error, sizeof(error)))
            std::fprintf(stderr, "CraftSprint: player model GPU upload failed: %s\n", error);
    }
}

void PlayerModelRuntime::draw(const Mat4& viewProjection,
                              const Vec3& position, float scale) const {
    if (!renderer.isReady()) return;
    Mat4 model = Mat4::translate(position.x, position.y, position.z);
    model.multiply(Mat4::scale(scale, scale, scale));
    renderer.draw(viewProjection, model);
}
