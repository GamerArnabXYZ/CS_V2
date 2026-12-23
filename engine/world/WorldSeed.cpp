#include "WorldSeed.hpp"

namespace {
std::uint32_t mix32(std::uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return value;
}
}

std::uint32_t worldHash(std::uint32_t seed, std::int32_t x,
                        std::int32_t y, std::int32_t z) {
    std::uint32_t value = mix32(seed ^ 0x9e3779b9u);
    value = mix32(value ^ mix32(static_cast<std::uint32_t>(x) + 0x85ebca6bu));
    value = mix32(value ^ mix32(static_cast<std::uint32_t>(y) + 0xc2b2ae35u));
    value = mix32(value ^ mix32(static_cast<std::uint32_t>(z) + 0x27d4eb2fu));
    return value;
}
