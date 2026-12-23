#ifndef CRAFTSPRINT_WORLD_WORLD_SEED_HPP
#define CRAFTSPRINT_WORLD_WORLD_SEED_HPP

#include <cstdint>

// Explicit integer mixing keeps generation stable across Android and WebAssembly.
std::uint32_t worldHash(std::uint32_t seed, std::int32_t x,
                        std::int32_t y, std::int32_t z);

#endif
