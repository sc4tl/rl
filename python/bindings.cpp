// Python bindings: `import rlcpp`.
// Rule of thumb: loops run in C++, Python only sweeps parameters and plots.
// Each run_* function returns raw [runs, steps] arrays; averaging happens in numpy.
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <cstdint>

#include "bandits/testbed.hpp"
#include "core/random.hpp"
#include "core/random_agent.hpp"
#include "core/run.hpp"

namespace py = pybind11;
using namespace py::literals;

namespace {

// `runs` independent testbeds, `steps` steps each: the raw data behind S&B Fig. 2.2.
// make_agent(k, seed) builds a fresh agent per run.
template <typename MakeAgent>
py::tuple run_testbed(MakeAgent make_agent, int runs, int steps, int k, std::uint64_t seed) {
    py::array_t<double> rewards({runs, steps});
    py::array_t<bool> optimal({runs, steps});
    auto R = rewards.mutable_unchecked<2>();
    auto O = optimal.mutable_unchecked<2>();
    for (int run = 0; run < runs; ++run) {
        rl::bandits::Testbed env{k, rl::derive_seed(seed, run, rl::Stream::Environment)};
        auto agent = make_agent(k, rl::derive_seed(seed, run, rl::Stream::Agent));
        const int best = env.optimal_action();
        rl::run_episode(env, agent, steps, [&](int t, int a, double r) {
            R(run, t) = r;
            O(run, t) = (a == best);
        });
    }
    return py::make_tuple(rewards, optimal);
}

}  // namespace

PYBIND11_MODULE(rlcpp, m) {
    m.doc() = "C++ RL course: environments, agents and experiment runners";

    m.def(
        "derive_seed",
        [](std::uint64_t base, std::uint64_t run, int stream) {
            return rl::derive_seed(base, run, static_cast<rl::Stream>(stream));
        },
        "base_seed"_a, "run"_a, "stream"_a, "stream: 0 = environment, 1 = agent");

    py::class_<rl::bandits::Testbed>(m, "Testbed", "k-armed testbed, S&B Sec. 2.3")
        .def(py::init<int, std::uint32_t, double>(), "k"_a, "seed"_a, "q_star_mean"_a = 0.0)
        .def("reset", &rl::bandits::Testbed::reset)
        .def(
            "step",
            [](rl::bandits::Testbed& env, int a) {
                auto s = env.step(a);
                return py::make_tuple(s.reward, s.next_state, s.terminal);
            },
            "action"_a, "Returns (reward, next_state, terminal)")
        .def_property_readonly("q_star", &rl::bandits::Testbed::q_star)
        .def_property_readonly("optimal_action", &rl::bandits::Testbed::optimal_action)
        .def_property_readonly("num_actions", &rl::bandits::Testbed::num_actions);

    m.def(
        "run_testbed_random",
        [](int runs, int steps, int k, std::uint64_t seed) {
            return run_testbed([](int n, std::uint32_t s) { return rl::RandomAgent{n, s}; }, runs, steps, k, seed);
        },
        "runs"_a = 2000, "steps"_a = 1000, "k"_a = 10, "seed"_a = 0,
        "Uniform-random agent. Returns (rewards, optimal), both shaped [runs, steps].");
}
