#pragma once
#include <cstdint>
#include <random>

#include "core/random.hpp"

namespace rl {

// Uniform random policy pi(a|s) = 1/|A| for any environment with actions 0..n-1.
// It never learns. Useful as a baseline and to test the loop.
class RandomAgent {
public:
    RandomAgent(int num_actions, std::uint32_t seed) : rng_{seed}, dist_{0, num_actions - 1} {}

    template <typename S>
    int start(const S&) { return dist_(rng_); }
    template <typename S>
    int step(double, const S&) { return dist_(rng_); }
    void end(double) {}

private:
    Rng rng_;
    std::uniform_int_distribution<int> dist_;
};

}  // namespace rl
