#pragma once
#include <utility>

#include "core/interface.hpp"

namespace rl {

struct EpisodeStats {
    double total_reward = 0.0;  // undiscounted R_1 + ... + R_T, what we plot
    int length = 0;             // number of transitions T
    bool terminated = false;    // false: stopped by max_steps (truncated)
};

struct NoOp {
    void operator()(auto&&...) const {}
};

// Runs one episode. For continuing tasks (bandits) max_steps is the run length.
// on_step(t, A_t, R_{t+1}) is called after every transition, for per-step logging.
//
// Truncation is not termination: at max_steps we just stop. The agent's last step()
// already made its (bootstrapped) update, and end() is not called, because end()
// treats the next state as terminal with value 0. This matters once we use time
// limits on episodic tasks (Mountain Car, Module 8).
template <Environment E, Agent<E> A, typename OnStep = NoOp>
EpisodeStats run_episode(E& env, A& agent, int max_steps, OnStep&& on_step = {}) {
    EpisodeStats stats;
    auto action = agent.start(env.reset());
    for (int t = 0; t < max_steps; ++t) {
        auto [reward, next_state, terminal] = env.step(action);
        stats.total_reward += reward;
        ++stats.length;
        on_step(t, action, reward);
        if (terminal) {
            agent.end(reward);
            stats.terminated = true;
            break;
        }
        action = agent.step(reward, std::as_const(next_state));
    }
    return stats;
}

}  // namespace rl
