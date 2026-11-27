#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bandits/testbed.hpp"
#include "core/random_agent.hpp"

using rl::bandits::Testbed;

static_assert(rl::Environment<Testbed>);
static_assert(rl::Agent<rl::RandomAgent, Testbed>);

TEST_CASE("Testbed: same seed gives the same problem and the same rewards") {
    Testbed a{10, 42}, b{10, 42};
    CHECK(a.q_star() == b.q_star());
    for (int i = 0; i < 100; ++i) CHECK(a.step(i % 10).reward == b.step(i % 10).reward);
}

TEST_CASE("Testbed: sample mean of an arm's rewards converges to q*(a)") {
    Testbed env{10, 7};
    constexpr int n = 20'000;  // standard error 1/sqrt(n) ~ 0.007
    for (int a = 0; a < env.num_actions(); ++a) {
        double sum = 0.0;
        for (int i = 0; i < n; ++i) sum += env.step(a).reward;
        CHECK_THAT(sum / n, Catch::Matchers::WithinAbs(env.q_star()[static_cast<std::size_t>(a)], 0.05));
    }
}

TEST_CASE("Testbed: optimal_action is argmax q*") {
    Testbed env{10, 3};
    for (double q : env.q_star()) CHECK(q <= env.q_star()[static_cast<std::size_t>(env.optimal_action())]);
}
