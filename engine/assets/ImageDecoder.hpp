#ifndef CRAFTSPRINT_IMAGE_DECODER_HPP
#define CRAFTSPRINT_IMAGE_DECODER_HPP

#include <cstddef>
#include <vector>

struct DecodedImageRGBA {
    unsigned int width;
    unsigned int height;
    std::vector<unsigned char> pixels;

    DecodedImageRGBA();
    void clear();
};

// Decodes embedded PNG data into tightly packed, top-to-bottom RGBA8 pixels.
// Images are capped at 2048px per side and 1,048,576 total pixels.
bool decodePngRgba(const unsigned char* bytes, std::size_t byteCount,
                   DecodedImageRGBA* image, char* error,
                   std::size_t errorCapacity);

#endif
