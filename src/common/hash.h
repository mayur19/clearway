// Seeded hashing. Every generated value comes from a hash of (seed, place),
// never from a running random stream, so any bay of any revision can be
// produced on its own and still match a full run.
#pragma once
#include <cstddef>
#include <cstdint>

namespace cw {

constexpr uint64_t splitmix64(uint64_t x) {
  x += 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
  return x ^ (x >> 31);
}

constexpr uint64_t mix(uint64_t a, uint64_t b) { return splitmix64(a ^ splitmix64(b)); }

template <class... T>
constexpr uint64_t mixn(uint64_t a, T... rest) {
  ((a = mix(a, static_cast<uint64_t>(rest))), ...);
  return a;
}

inline uint64_t fnv1a64(const void* data, size_t n, uint64_t h = 0xcbf29ce484222325ull) {
  const auto* p = static_cast<const unsigned char*>(data);
  for (size_t i = 0; i < n; ++i) {
    h ^= p[i];
    h *= 0x100000001b3ull;
  }
  return h;
}

}  // namespace cw
