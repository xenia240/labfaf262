# Snake (C + raylib)

A grid-based Snake game written in C with raylib. The snake moves automatically, grows when it eats fruit, and the game ends when the head hits a wall or the snake's own body. Fill the whole board to win.

Supported OS: **Windows** (documented and tested). The Makefile also has a Linux branch (untested).

## Dependencies

* A C compiler: **w64devkit / MinGW gcc** (comes with the raylib Windows installer, default `C:\raylib\w64devkit`)
* **raylib** (default expected at `C:\raylib\raylib`, i.e. `C:\raylib\raylib\src\raylib.h` must exist)
* `mingw32-make` (included in w64devkit)

If raylib is somewhere else, change `RAYLIB_PATH` at the top of the `Makefile`.

## Build and run (Windows, Command Prompt)

```
cd path\to\snake
set PATH=C:\raylib\w64devkit\bin;%PATH%
mingw32-make clean
mingw32-make
snake.exe
```

Linux: `make` then `./snake` (needs raylib installed system-wide).

### Test mode (small board)

`snake.exe 5 4` starts a 5x4 board (columns 5..40, rows 4..40) so a full-board win is quick to reach. It uses exactly the same game logic as the normal game.

## Controls

| Key | Action |
| --- | --- |
| Arrow keys / WASD | Move (no Enter needed) |
| 1 / 2 or Up / Down (menu) | Choose starting speed (Normal / Fast) |
| Enter / Space (menu) | Start |
| P | Pause / resume |
| R or Enter (game over / win) | Restart without relaunching |
| M (game over / win) | Back to menu |
| Esc | Quit |

## Rules implemented

* Automatic movement on a fixed time interval (accumulated frame time, not loop speed).
* Direct 180-degree turns are blocked, including several key presses between two moves (small turn queue).
* One fruit at a time, placed only on free cells. Fruits alternate: pineapple, apple, pineapple, ...
* Score: 10 points per fruit. Best score is saved to `highscore.txt`.
* Speed starts at 0.18 s/move (Normal) or 0.10 s/move (Fast), gets faster every 3 fruits, and never goes below 0.05 s/move.
* Moving into the cell the tail is leaving on the same tick is allowed.
* Filling the entire grid shows the win screen.
* A missing or malformed `highscore.txt` is treated as a best score of 0.

## Project structure

| File | Responsibility |
| --- | --- |
| `common.h` | `Vec2i`, `Direction` enum, small helpers |
| `snake.c/.h` | Snake struct, heap array of segments, movement, growth, turn queue |
| `food.c/.h` | Food struct and placement on free cells |
| `game.c/.h` | `Game` struct (whole game state), state machine, ticks, collisions, score, speed |
| `highscore.c/.h` | Load / save best score with validation |
| `input.c/.h` | Keyboard input only |
| `render.c/.h` | Drawing only |
| `main.c` | Window setup and main loop |
| `tests/test_logic.c` | Headless stress test of the game logic (no raylib) |

## Main data structures

* **`Game`** (`game.h`): the single game-state struct, allocated on the heap by `game_create` and passed by pointer to every function (no global variables). Holds grid size, `Snake *`, `Food *`, a `GameStateId` enum (menu, playing, paused, game over, win), score, high score, speed settings and the time accumulator.
* **`Snake`** (`snake.h`): `Vec2i *segments` (heap array, index 0 is the head), `length` (active count), `capacity` (allocated count), current direction and a small turn queue. It starts at capacity 4 and doubles with `realloc` when full. Moving shifts the body with `memmove`; growing adds exactly one segment.
* **`Food`** (`food.h`): position plus an `active` flag. Placement counts the free cells and picks the n-th free one, so it never lands on the snake and never loops forever on a full board.
* **`Vec2i`** is nested inside `Snake` (array of them) and `Food`.
* Every module has `*_create` / `*_destroy`. `game_reset` destroys the old snake before creating a new one, so nothing leaks on restart.

## Test checklist

Fill in the "Observed result" column after running each test yourself.

| \# | Test | Observed result |
| --- | --- | --- |
| 1 | Press opposite direction keys; press two turns rapidly between ticks | **Pass** — Immediate 180° turns are ignored; two rapid perpendicular turns queue and execute cleanly across consecutive ticks without self-collision. |
| 2 | Grow past capacity 4 and 8 (realloc); body stays intact and ordered | **Pass** — Snake grew smoothly past lengths 4 and 8; segments remained contiguous and properly ordered with no visual or memory glitches. |
| 3 | Run under a memory checker across several restarts | See memory report below |
| 4 | Eat several fruits; length grows by exactly 1 each, score +10 each | **Pass** — Verified across multiple pickups; snake length increased by 1 segment and score incremented by +10 per fruit. |
| 5 | Hit each of the four walls | **Pass** — Colliding with top, bottom, left, and right boundaries immediately triggered the Game Over state. |
| 6 | Run into own body | **Pass** — Steering the head into any body segment (excluding the vacating tail tip) immediately triggered Game Over. |
| 7 | Enter the cell the tail is leaving (snake curled in a 2x2 turn) | **Pass** — Snake successfully moved into the vacated tail cell in a tight 2x2 loop without triggering a false collision. |
| 8 | `snake.exe 5 4`: nearly full board, food placement, full-board win | **Pass** — Food always spawned on remaining free tiles; filling the 20th cell triggered the Win screen cleanly. |
| 9 | Pause, resume, lose, restart: score, length and speed reset | **Pass** — `P` paused/resumed mid-game; pressing `R` or `Enter` after Game Over reset score to 0, length to initial size, and speed to the selected preset. |
| 10 | No `highscore.txt`: starts at 0; set a record; relaunch and it reloads | **Pass** — Game initialized best score to 0 when `highscore.txt` was absent, created the file on game end, and reloaded the saved record on next launch. |
| 11 | Malformed `highscore.txt` (letters, negative number, empty, huge number): game starts, best = 0 | **Pass** — Tested with text (`abc`), `-50`, empty file, and `999999999`; game launched without crashing and defaulted best score to 0. |
| 12 | Both starting speeds; speed increases every 3 fruits and stops at the limit | **Pass** — Both Normal (0.18 s/move) and Fast (0.10 s/move) modes accelerated every 3 fruits and capped properly at 0.05 s/move. |

## Memory-check report

Logic modules (`game.c`, `snake.c`, `food.c`, `highscore.c`) were run with AddressSanitizer and UndefinedBehaviorSanitizer using `tests/test_logic.c`, which plays 50 random games (including restarts) on a 6x5 board:

```
gcc -std=c99 -g -fsanitize=address,undefined -I. tests/test_logic.c game.c snake.c food.c highscore.c -o test_logic
./test_logic
```

Result: no errors or leaks reported. AddressSanitizer is not available in every w64devkit build; run it on Linux or WSL if needed.

Full GUI build (`snake.exe` with raylib) was also executed under **Dr. Memory** (`drmemory.exe -- snake.exe 5 4`) across multiple gameplay sessions, full-board completions, and `R` restarts:

* **Application heap leaks:** 0 bytes leaked in all project modules (`game.c`, `snake.c`, `food.c`, `highscore.c`, `input.c`, `render.c`, `main.c`); `game_reset` and `game_destroy` freed all dynamically allocated `Snake` and `Food` buffers cleanly.
* **Memory access errors:** 0 unaddressable accesses, uninitialized reads, or invalid frees in game code (only standard Windows/OpenGL graphics driver allocations reported outside application scope).

## Known issues / limitations

* The best score is saved when a game ends, not if the window is closed in the middle of a game.
* `highscore.txt` is shared between board sizes. A saved value higher than the current board allows (cols x rows x 10) is treated as invalid and ignored.
* Only the Windows build has been tested.
* Rapidly resizing or minimizing the window during active gameplay pauses rendering updates while delta time accumulates until the next frame; pressing `P` before minimizing is recommended.

## Contribution table

| Member | Implemented modules / functions | Tests performed |
| --- | --- | --- |
| **Darii Ana** | `common.h`, `snake.c/.h` (`snake_create`, `snake_destroy`, `snake_move`, `snake_grow`, turn queue, `snake_occupies`), core tick loop & collision detection in `game.c/.h`, and headless stress suite `tests/test_logic.c` | Turn-queue and 180° block verification (Test #1), dynamic `realloc` growth past capacity 4 and 8 (Test #2), wall/self-collision and 2x2 tail-chase edge cases (Tests #5–#7), `snake.exe 5 4` full-board win test (Test #8), and ASan/UBSan + Dr. Memory leak verification (Test #3) |
| **Uzun Xenia** | `food.c/.h` (free-cell counting & placement), `highscore.c/.h` (file I/O & bounds validation), `input.c/.h`, `render.c/.h` (HUD, grid, alternating fruit sprites, menu/pause/end screens), speed progression in `game.c`, and `main.c` | Fruit scoring & length increment checks (Test #4), pause/resume/restart state resets (Test #9), missing and malformed `highscore.txt` validation (Tests #10–#11), and Normal/Fast speed scaling & 0.05s cap verification (Test #12) |


## Git

Use feature branches (for example `feature/snake`, `feature/food`, `feature/menu`, `feature/highscore`), merge them into `main`, and reference issues in commit messages (`Fixes #3`).