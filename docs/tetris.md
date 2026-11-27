# The Tetris environment (`cpp-tetris/Tetris`), as seen by an RL agent

Unmodified third-party code (Qt game). The game logic (`Piece`, `PieceFactory`, `Pile`,
`Boardgame`) does not depend on Qt; CMake builds it as `tetris_core`. The behaviour below
is pinned down by `tests/test_tetris_core.cpp`.

## State
- **Board:** `Pile`, 10 wide × 20 high (set in `main.cpp`), `vector<vector<int>>` indexed
  `[row][col]`, **row 0 is the top**. 0 = empty, 1–5 = a *random colour* (not the piece
  type), so for us it's binary occupancy.
- **Falling piece:** `Piece` = square shape matrix (3×3 for L J T S Z, 4×4 for I and O,
  with padding) plus position `(x, y)` of the matrix's top-left corner. It spawns at
  `x = 4`, `y = -size`, i.e. completely above the visible board.
- **Preview:** `getFollowingPiece()` shows one next piece.
- **Piece sequence:** i.i.d. uniform over the 7 shapes (no 7-bag). `PieceFactory::randPiece`
  builds a new `std::random_device`-seeded engine on every call, so **it can't be seeded**.
- Extras that don't matter for the dynamics: `score`, `lines`, `level`, observer `notify()`.

## Actions (public methods of `Boardgame`)
| Method | Effect |
|---|---|
| `movePieceLeft()` / `movePieceRight()` | shift by 1 if no collision, return success |
| `rotatePiece()` | rotate the matrix 90° clockwise if no collision (no wall kicks) |
| `movePieceDown()` / `tick()` | move down 1 (`tick` = gravity, same thing) |

No hard drop and no explicit no-op.

## Locking (lock delay)
`landed()` locks the piece only if it's called **twice in a row while the piece rests at
the same `y`** (member `landedY`). `landed()` is called by a blocked `movePieceDown`, a
blocked `movePieceLeft`, **every** `rotatePiece`, and `nextPiece`, but **not** by
`movePieceRight` (its call is unreachable code after `return`). A "hard drop" is therefore:
move down until it fails, then move down once more.

## Reward
On lock: `score += 100 · level · lines`, doubled for 4 lines (1/2/3/4 lines → 100/200/300/800
× level), with `level = lines / 8 + 1`. The score depends on the level, so as a reward it isn't
stationary. **For RL we use lines cleared per piece** (delta of `getLines()`).

## Termination
There's no done flag. Game over = `Pile::addPiece` throws `PlaceException` when a piece
locks with any cell above row 0. The exception can come out of any action that triggers a
lock.

## Reset
`clear()` then `nextPiece()` (what the GUI's `startGame` does). `clear()` doesn't reset
`landedY`.

## Notes for the adapter (Module 9, separate file under `src/tetris/`)
- **Action space:** use placements, not keystrokes. Action = (rotation 0–3, column),
  executed as rotate → shift → hard drop. That gives ≤ 40 actions per piece, one decision per
  piece, and makes afterstates (S&B 6.8) natural: copy the `Boardgame`, simulate each
  placement, score the resulting board with features.
- **Speed:** getters return by value, and `checkPileCollision` copies the whole board once
  per shape cell. We'll measure the cost before deciding whether that matters.
- **Seeding:** reproducible runs need a seedable `PieceFactory`. This requires changing the
  Tetris code (open question, see LEARNING_LOG).
- `Tests.cpp` in the original repo is stale (it expects 4×4 L pieces) and disabled.
