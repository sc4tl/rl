#pragma once
#include <algorithm>
#include <cstdint>
#include <random>
#include <vector>

#include "core/interface.hpp"
#include "core/random.hpp"

namespace rl::bandits {

// The k-armed testbed of S&B Sec. 2.3 (Fig. 2.1):
//   q*(a) ~ N(q_star_mean, 1), drawn once per instance;
//   R_t   ~ N(q*(A_t), 1).
// A bandit is an MDP with one state and no termination (a continuing task), so State
// is a dummy int and step() never reports terminal.
class Testbed {
public:
    using State = int;
    using Action = int;

    Testbed(int k, std::uint32_t seed, double q_star_mean = 0.0)
        : rng_{seed}, q_star_(static_cast<std::size_t>(k)) {
        std::normal_distribution<double> dist{q_star_mean, 1.0};
        for (auto& q : q_star_) q = dist(rng_);
    }

    State reset() { return 0; }

    Step<State> step(Action a) {
        std::normal_distribution<double> reward{q_star_.at(static_cast<std::size_t>(a)), 1.0};
        return {reward(rng_), 0, false};
    }

    int num_actions() const { return static_cast<int>(q_star_.size()); }
    const std::vector<double>& q_star() const { return q_star_; }
    int optimal_action() const {
        return static_cast<int>(std::ranges::max_element(q_star_) - q_star_.begin());
    }

private:
    Rng rng_;
    std::vector<double> q_star_;
};

}  // namespace rl::bandits
