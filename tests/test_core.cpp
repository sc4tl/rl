#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>

#include "core/csv_logger.hpp"
#include "core/interface.hpp"
#include "core/random.hpp"
#include "core/run.hpp"

namespace {

// Chain 0 -> 1 -> 2 (terminal), reward 1 per transition, actions ignored.
struct Chain {
    using State = int;
    using Action = int;
    int s = 0;
    State reset() { return s = 0; }
    rl::Step<State> step(Action) {
        ++s;
        return {1.0, s, s == 2};
    }
};

struct CountingAgent {
    int starts = 0, steps = 0, ends = 0;
    int start(const int&) { return ++starts, 0; }
    int step(double, const int&) { return ++steps, 0; }
    void end(double) { ++ends; }
};

static_assert(rl::Environment<Chain>);
static_assert(rl::Agent<CountingAgent, Chain>);

}  // namespace

TEST_CASE("run_episode: start once, step for non-terminal states, end on termination") {
    Chain env;
    CountingAgent agent;
    const auto stats = rl::run_episode(env, agent, 100);
    CHECK(stats.total_reward == 2.0);
    CHECK(stats.length == 2);
    CHECK(stats.terminated);
    CHECK(agent.starts == 1);
    CHECK(agent.steps == 1);
    CHECK(agent.ends == 1);
}

TEST_CASE("run_episode: truncation by max_steps does not call end()") {
    Chain env;
    CountingAgent agent;
    const auto stats = rl::run_episode(env, agent, 1);
    CHECK(stats.length == 1);
    CHECK_FALSE(stats.terminated);
    CHECK(agent.ends == 0);
}

TEST_CASE("derive_seed is deterministic and separates runs and streams") {
    using rl::Stream;
    CHECK(rl::derive_seed(0, 3, Stream::Agent) == rl::derive_seed(0, 3, Stream::Agent));
    CHECK(rl::derive_seed(0, 3, Stream::Agent) != rl::derive_seed(0, 4, Stream::Agent));
    CHECK(rl::derive_seed(0, 3, Stream::Agent) != rl::derive_seed(0, 3, Stream::Environment));
    CHECK(rl::derive_seed(0, 3, Stream::Agent) != rl::derive_seed(1, 3, Stream::Agent));
}

TEST_CASE("CsvLogger writes header and rows, rejects wrong column count") {
    const auto path = std::filesystem::temp_directory_path() / "rl_test_csv" / "out.csv";
    {
        rl::CsvLogger log{path, {"a", "b"}};
        log.row(1, 2.5);
        CHECK_THROWS_AS(log.row(1), std::invalid_argument);
    }
    std::ifstream in{path};
    std::stringstream content;
    content << in.rdbuf();
    CHECK(content.str() == "a,b\n1,2.5\n");
    std::filesystem::remove_all(path.parent_path());
}
