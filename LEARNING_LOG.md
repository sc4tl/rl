# Learning log

## Current position
**Module 0 (Setup): done.** Next up: **Module 1, Bandits** (Silver L9 → S&B Ch. 2).

## Module overview
| # | Module | Status |
|---|---|---|
| 0 | Setup | done 2026-11-14 |
| 1 | Bandits | next |
| 2–12 | see curriculum | — |

## What I implemented myself
_(nothing yet: Module 1 is the first "you build, I adapt" module)_

## Open questions / decisions pending
1. **Tetris seeding (decide before Module 9).** `PieceFactory::randPiece` uses
   `std::random_device`, so piece sequences can't be reproduced. Options:
   (a) small patch to the Tetris code: a seeded `std::mt19937` member in `PieceFactory` and a
   seed argument for `Boardgame` (about 5 lines, needs your OK); (b) leave Tetris untouched and
   accept non-reproducible piece sequences. Recommendation: (a).
2. **Where is the RTX 5090?** This Mac can't use it. Module 11+ needs the Linux/Windows box.
   Note: the same seed gives identical `std::normal_distribution` output only on the same standard
   library (libc++ here, libstdc++ on Linux).
3. `git init` the repo? (`.gitignore` is already there.)

## Sessions

### Session 1 (2026-11-14): Module 0 setup
**Did**
- Read the Tetris code, summary in `docs/tetris.md`. Key facts: 10×20 binary board, keystroke
  actions (left/right/rotate/down), lock delay (the piece locks on the 2nd blocked down move),
  game over = `PlaceException`, score depends on the level → use lines cleared as the reward,
  unseedable piece RNG. Plan: placement actions (rotation, column) + afterstates.
- CMake (C++20, presets, Ninja), Catch2 tests (10, all pass), pybind11 module `rlcpp`,
  project venv, notebook `notebooks/00_setup.ipynb`.
- Core design (`src/core/interface.hpp`): `Environment` and `Agent` are **C++20 concepts**.
  The agent follows the **RL-Glue** shape `start(S0)→A0`, `step(R,S')→A'`, `end(R)`. SARSA,
  Q-learning and MC all fit this shape (S&B Fig. 3.1, Silver L1).
- `run_episode`: truncation (max_steps) ≠ termination, so `end()` is called only on true
  terminal states. This will matter for bootstrapping in Mountain Car.
- Seeding: one engine per object; `derive_seed(base, run, stream)` gives the env and the agent
  independent streams per run.
- Sanity check: the random agent on the 10-armed testbed gives mean reward ≈ 0 and optimal
  action ≈ 10% (= 1/k), flat over time. As expected.

**Learned:** agent–environment interface and the RL-Glue protocol; why an agent needs `A_{t+1}`
before it can do a SARSA update.

**Next session goal (Module 1, part 1, ~1 h)**
- Prep (optional): Silver L1; S&B Ch. 1 and Sec. 2.1–2.4.
- Concept: action values, sample averages → incremental update
  `Q_{n+1} = Q_n + (1/n)(R_n − Q_n)` (derivation), and constant α as a 1st-order IIR low-pass
  filter / exponential recency weighting (S&B 2.5). Stochastic approximation conditions (2.7).
- I write `src/bandits/epsilon_greedy.hpp` (sample-average ε-greedy, S&B box p. 32).
- You predict, then we run: ε ∈ {0, 0.01, 0.1}, i.e. reproduce S&B Fig. 2.2.
- Then your turn: optimistic initial values (2.6) and UCB (2.7).

## Commands
```sh
cmake --preset default && cmake --build --preset default && ctest --preset default
./build/bandit_demo [runs] [steps] [seed] [out.csv]
.venv/bin/jupyter lab notebooks/
```
