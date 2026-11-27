#pragma once
// The agent–environment interface (Silver L1, S&B Fig. 3.1 / Sec. 3.1).
//
// Both sides are C++20 concepts, not virtual base classes: any type with the right
// members works, and the compiler checks it at the call site. No virtual dispatch
// in the inner loop, and no inheritance needed to plug in a new algorithm.
#include <concepts>

namespace rl {

// One transition: R_{t+1}, S_{t+1}, and whether S_{t+1} is terminal.
template <typename State>
struct Step {
    double reward;
    State next_state;
    bool terminal;
};

template <typename E>
concept Environment = requires(E env, const typename E::Action& a) {
    typename E::State;
    typename E::Action;
    { env.reset() } -> std::same_as<typename E::State>;  // S_0
    { env.step(a) } -> std::same_as<Step<typename E::State>>;
};

// RL-Glue style agent, the interface used by the S&B authors' Coursera course:
//   start(S_0)            -> A_0
//   step(R_{t+1}, S_{t+1}) -> A_{t+1}   (most algorithms learn here)
//   end(R_T)                            (final update; terminal state has value 0)
// It fits every algorithm in the book: SARSA has A_{t+1} in hand before its update,
// Q-learning ignores it, Monte Carlo buffers the episode and learns in end().
template <typename A, typename E>
concept Agent = Environment<E> && requires(A agent, const typename E::State& s, double r) {
    { agent.start(s) } -> std::same_as<typename E::Action>;
    { agent.step(r, s) } -> std::same_as<typename E::Action>;
    agent.end(r);
};

}  // namespace rl
