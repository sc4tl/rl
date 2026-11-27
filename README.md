# RL in C++: from bandits to a Tetris agent

Course repo following Silver's RL lectures and Sutton & Barto (2nd ed.). Progress: `LEARNING_LOG.md`.

## Build
```sh
python3 -m venv .venv && .venv/bin/pip install pybind11 numpy pandas matplotlib jupyterlab   # once
cmake --preset default && cmake --build --preset default && ctest --preset default
echo "$PWD/build/python" > .venv/lib/python3*/site-packages/rlcpp_build.pth                    # once: `import rlcpp`
```
`cmake --preset debug` builds with ASan/UBSan into `build-debug/`. Without Python:
`cmake -B build -DRL_BUILD_PYTHON=OFF`.

## Layout
| Path | Contents |
|---|---|
| `src/core/` | Agent/Environment concepts (`interface.hpp`), episode loop, seeding, CSV logger |
| `src/<module>/` | One folder per algorithm family (`bandits/`, later `dp/`, `mc/`, `td/`, …) |
| `apps/` | Small executables that run an experiment and write `results/*.csv` |
| `python/bindings.cpp` | pybind11 module `rlcpp` |
| `tests/` | Catch2 unit tests |
| `notebooks/` | Plots and experiments, one notebook per module |
| `docs/tetris.md` | The Tetris environment's interface, summarized |
| `cpp-tetris/` | The original Tetris game, unmodified |
