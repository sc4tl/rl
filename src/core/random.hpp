#pragma once
// Seeding rules for the whole repo:
//   - every object that needs randomness owns its own engine, seeded in its constructor;
//   - no global or static RNG, no std::random_device;
//   - per-run seeds come from derive_seed(base_seed, run, stream).
// Then a run is fully determined by (base_seed, run).
//
// Caveat: std::mt19937 is specified bit-exactly, but std::normal_distribution etc. are
// not. The same seed gives the same results on one standard library (libc++ on the Mac),
// but not necessarily between the Mac and a Linux/libstdc++ machine.
#include <cstdint>
#include <random>

namespace rl {

using Rng = std::mt19937;

// SplitMix64 mixing function (Steele, Lea & Flood 2014). Neighbouring inputs give
// unrelated outputs, so seeds for run 0, 1, 2, ... are well separated.
constexpr std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

// Independent streams per run, so the agent's exploration noise and the environment's
// dynamics never share random numbers.
enum class Stream : std::uint64_t { Environment = 0, Agent = 1 };

constexpr std::uint32_t derive_seed(std::uint64_t base_seed, std::uint64_t run, Stream stream) {
    std::uint64_t x = splitmix64(base_seed);
    x = splitmix64(x ^ run);
    x = splitmix64(x ^ static_cast<std::uint64_t>(stream));
    return static_cast<std::uint32_t>(x >> 32);
}

}  // namespace rl
