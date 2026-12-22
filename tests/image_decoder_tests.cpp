#include "engine/assets/ImageDecoder.hpp"
#include "engine/assets/TextureAsset.hpp"

#include <cstdio>
#include <vector>

namespace {
int failures = 0;

void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

void testPngRgbaDecode() {
    // A valid 2x2 RGBA PNG: red, half-alpha green, blue, transparent white.
    const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,
        0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,
        0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x02,
        0x08,0x06,0x00,0x00,0x00,0x72,0xb6,0x0d,0x24,
        0x00,0x00,0x00,0x15,0x49,0x44,0x41,0x54,
        0x78,0x9c,0x63,0xf8,0xcf,0xc0,0xf0,0x1f,
        0x08,0x1b,0x18,0x80,0x34,0x08,0x30,0x00,
        0x00,0x43,0xd3,0x08,0x79,0xc9,0x15,0x1c,0x0f,
        0x00,0x00,0x00,0x00,0x49,0x45,0x4e,0x44,
        0xae,0x42,0x60,0x82
    };
    DecodedImageRGBA image;
    char error[160] = {};
    const bool decoded = decodePngRgba(png, sizeof(png), &image, error, sizeof(error));
    check(decoded, "Valid PNG decodes");
    check(image.width == 2 && image.height == 2, "PNG dimensions are preserved");
    check(image.pixels.size() == 16, "PNG output is tightly packed RGBA8");
    if (image.pixels.size() == 16) {
        check(image.pixels[0] == 255 && image.pixels[1] == 0 &&
              image.pixels[2] == 0 && image.pixels[3] == 255,
              "First pixel RGBA channels are preserved");
        check(image.pixels[7] == 128, "PNG alpha channel is preserved");
        check(image.pixels[11] == 255, "Blue pixel alpha is preserved");
        check(image.pixels[15] == 0, "Transparent pixel alpha is preserved");
    }
}

void testExternalSkinOverrideSurvivesModelReload() {
    DecodedImageRGBA external;
    external.width = 2;
    external.height = 2;
    external.pixels.assign(16, 0x7f);

    DecodedImageRGBA reloadedModelSkin;
    reloadedModelSkin.width = 2;
    reloadedModelSkin.height = 2;
    reloadedModelSkin.pixels.assign(16, 0x11);
    check(copyCompatibleTextureOverride(external, &reloadedModelSkin),
          "External skin is compatible with a reloaded model UV layout");
    check(reloadedModelSkin.pixels[0] == 0x7f,
          "External skin pixels are retained across model reload");

    DecodedImageRGBA differentLayout;
    differentLayout.width = 64;
    differentLayout.height = 32;
    check(!copyCompatibleTextureOverride(external, &differentLayout),
          "External skin is not applied to a different UV texture layout");
}

void testExternalTextureDimensions() {
    const unsigned char png[] = {
        0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,
        0x00,0x00,0x00,0x0d,0x49,0x48,0x44,0x52,
        0x00,0x00,0x00,0x02,0x00,0x00,0x00,0x02,
        0x08,0x06,0x00,0x00,0x00,0x72,0xb6,0x0d,0x24,
        0x00,0x00,0x00,0x15,0x49,0x44,0x41,0x54,
        0x78,0x9c,0x63,0xf8,0xcf,0xc0,0xf0,0x1f,
        0x08,0x1b,0x18,0x80,0x34,0x08,0x30,0x00,
        0x00,0x43,0xd3,0x08,0x79,0xc9,0x15,0x1c,0x0f,
        0x00,0x00,0x00,0x00,0x49,0x45,0x4e,0x44,
        0xae,0x42,0x60,0x82
    };
    TextureAsset texture;
    char error[160] = {};
    check(loadExternalPngTexture(png, sizeof(png), 2, 2, &texture, error, sizeof(error)),
          "External PNG with matching skin dimensions loads");
    check(texture.image.width == 2 && texture.image.height == 2,
          "External texture dimensions are retained");
    check(!loadExternalPngTexture(png, sizeof(png), 64, 64, &texture, error, sizeof(error)),
          "External PNG with incompatible UV dimensions is rejected");
    check(texture.image.pixels.empty(), "Rejected external texture clears output");
}

void testInvalidInputClearsOutput() {
    DecodedImageRGBA image;
    image.width = 10;
    image.height = 10;
    image.pixels.push_back(42);
    char error[160] = {};
    check(!decodePngRgba(nullptr, 0, &image, error, sizeof(error)),
          "Null PNG input is rejected");
    check(image.width == 0 && image.height == 0 && image.pixels.empty(),
          "Failed decode clears previous output");
    check(error[0] != '\0', "Decode failure provides a diagnostic");
}
}

int main() {
    testPngRgbaDecode();
    testExternalTextureDimensions();
    testExternalSkinOverrideSurvivesModelReload();
    testInvalidInputClearsOutput();
    return failures == 0 ? 0 : 1;
}
