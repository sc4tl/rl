// Module 0 smoke test: a uniform-random agent on the 10-armed testbed.
// Writes one CSV row per step; notebooks/00_setup.ipynb plots it.
//
// Usage: bandit_demo [runs=200] [steps=1000] [seed=0] [out=results/bandit_random.csv]
#include <cstdint>
#include <iostream>
#include <string>

#include "bandits/testbed.hpp"
#include "core/csv_logger.hpp"
#include "core/random.hpp"
#include "core/random_agent.hpp"
#include "core/run.hpp"

int main(int argc, char** argv) {
    const int runs = argc > 1 ? std::stoi(argv[1]) : 200;
    const int steps = argc > 2 ? std::stoi(argv[2]) : 1000;
    const std::uint64_t seed = argc > 3 ? std::stoull(argv[3]) : 0;
    const std::string out = argc > 4 ? argv[4] : "results/bandit_random.csv";
    constexpr int k = 10;

    rl::CsvLogger log{out, {"run", "step", "action", "reward", "optimal"}};
    double reward_sum = 0.0;
    long optimal_count = 0;

    for (int run = 0; run < runs; ++run) {
        rl::bandits::Testbed env{k, rl::derive_seed(seed, run, rl::Stream::Environment)};
        rl::RandomAgent agent{k, rl::derive_seed(seed, run, rl::Stream::Agent)};
        const int best = env.optimal_action();
        rl::run_episode(env, agent, steps, [&](int t, int a, double r) {
            log.row(run, t, a, r, a == best ? 1 : 0);
            reward_sum += r;
            optimal_count += (a == best);
        });
    }

    const double n = static_cast<double>(runs) * steps;
    std::cout << "mean reward " << reward_sum / n << ", optimal action " << 100.0 * optimal_count / n
              << " %\nwrote " << out << '\n';
}
