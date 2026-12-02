# Battleship in C17 (Two-Player Hot-Seat Terminal Edition)

> **Target Environment:** macOS · Ghostty Terminal · Apple Clang 21.0.0 (`-std=c17 -Wall -Wextra -Werror`, `__STDC_VERSION__ = 201710L`) · C17 Standard Library Only

---

## 1. Problem Statement and Rules

This project implements a two-player, hot-seat, turn-based **Battleship** game in pure ISO C17 with minimal ANSI terminal graphics. Because both human players share a single Ghostty terminal on macOS, the program enforces strict visual isolation between turns so neither player can view the other's ship positions.

### Game Rules Implemented
- **Grid & Fleet:** `10×10` grid (columns `A–J`, rows `1–10`) with the standard 5-ship fleet: **Carrier (5)**, **Battleship (4)**, **Cruiser (3)**, **Submarine (3)**, and **Destroyer (2)**.
- **Manual Ship Placement:** Player 1 places all 5 ships manually (start coordinate such as `A1` + orientation `H` or `V`), followed by a blank handoff screen (`PASS THE DEVICE TO PLAYER 2`) before Player 2 places their fleet. Out-of-bounds or overlapping placements are rejected without advancing.
- **Turn-Based Attacks:** Players strictly alternate one shot per turn. During a turn, the active player sees:
  1. **Enemy Tracking Layout:** Past hits (`🔥`), past misses (`\x1b[90mX\x1b[0m` grey `X`), and unknown cells (`.`) — unhit enemy ships remain hidden.
  2. **Your Map:** Own ships (`S`), opponent hits (`🔥`), and opponent misses (`X`).
- **Shot Resolution & Anti-Peeking Handoff:** Duplicate coordinates prompt again without consuming the turn. Valid shots immediately update the tracking grid and print hit/miss/sunk feedback. After pressing `Enter` to acknowledge, the screen and scrollback clear (`\x1b[2J\x1b[3J\x1b[H`), displaying only `PASS THE DEVICE TO PLAYER 2` (or `PLAYER 1`) until `Enter` is pressed to reveal the next player's boards.
- **Victory Condition:** The match ends immediately when all 5 ships of either player are sunk.

---

## 2. Two-Author Module Ownership Map

The codebase is partitioned into two balanced, self-contained components connected through clean header interfaces:

| Owner | Component | Files | Responsibilities |
| :--- | :--- | :--- | :--- |
| **Author 1** | Core Game Engine & State | `include/ship.h`, `src/ship.c`<br>`include/board.h`, `src/board.c`<br>`include/game.h`, `src/game.c` | Fleet definitions, `10×10` grid invariants, bounds/overlap validation, heap `GameState` lifecycle (`calloc`/`free`), shot resolution, win detection |
| **Author 2** | Terminal UI, Input & Loop | `include/input.h`, `src/input.c`<br>`include/ui.h`, `src/ui.c`<br>`src/main.c` | Safe `fgets` + pointer coordinate/orientation parsing, `stdin` drain, Ghostty ANSI rendering (`\x1b[90mX\x1b[0m`, `🔥`), handoff blanking, game loop |
| **Shared** | Build & Verification | `Makefile`, `tests/test_core.c` | Strict C17 compilation (`-Wall -Wextra -Werror`) and assertion-based unit tests |

### Dependency Direction
`main.c` (Author 2) coordinates `game.h` (Author 1) with `input.h` and `ui.h` (Author 2). Core engine modules (`ship.c`, `board.c`, `game.c`) have **zero dependency** on terminal I/O or ANSI UI, enabling headless unit testing in `tests/test_core.c`.

---

## 3. Placement and Turn Sequence Diagram

```text
+-------------------------------------------------------------------------+
| PHASE 1: MANUAL FLEET PLACEMENT                                         |
+-------------------------------------------------------------------------+
  [Player 1 places 5 ships] --(Enter)--> [CSI 2J/3J/H Blank Screen]
                                         "PASS THE DEVICE TO PLAYER 2"
                                                |
                                             (Enter)
                                                v
  [Player 2 places 5 ships] --(Enter)--> [CSI 2J/3J/H Blank Screen]
                                         "PASS THE DEVICE TO PLAYER 1"
                                                |
                                             (Enter)
                                                v
+-------------------------------------------------------------------------+
| PHASE 2: ALTERNATING ATTACK LOOP (until ships_remaining == 0)           |
+-------------------------------------------------------------------------+
  +---> [Clear Screen -> Show Active Player's Tracking + Own Map]
  |            |
  |     Prompt Coordinate (e.g., B7)
  |       |-- AlreadyTried / Invalid --> Print error, re-prompt same turn
  |       |-- Valid (Miss / Hit / Sunk)
  |            v
  |     [Re-render Updated Tracking Grid + Shot Feedback]
  |            |
  |       |-- All 5 Enemy Ships Sunk? --(YES)--> [Print VICTORY Banner -> game_destroy() -> Exit]
  |       |-- (NO)
  |            v
  |     [Press Enter to Acknowledge] --> [game_advance_turn()]
  |            |
  |            v
  |     [CSI 2J/3J/H Blank Screen: "PASS THE DEVICE TO PLAYER 1/2"]
  |            |
  +-------- (Enter)
```

---

## 4. C Concept Coverage Table (Oral Defense Reference)

| C Concept | File(s) | Exact Symbol / Function | Purpose & Oral Explanation Point |
| :--- | :--- | :--- | :--- |
| **Macros & Include Guards** | `include/board.h`, `include/ship.h`, `include/ui.h` | `BOARD_SIZE`, `FLEET_SIZE`, `NO_SHIP`, `ANSI_CLEAR_SCREEN`, `ANSI_GREY_MISS`, `UI_HIT_EMOJI` | Compile-time constants for grid dimensions and Ghostty ANSI escape sequences; `#ifndef` guards prevent double inclusion. |
| **Enumerations (`enum`)** | `include/ship.h`, `include/board.h`, `include/game.h`, `include/input.h` | `Orientation`, `CellState`, `ShotOutcome`, `InputStatus` | Replaces magic numbers with type-checked symbolic states for cells, shots, orientations, and parser results. |
| **`typedef` & `struct`** | `include/ship.h`, `include/board.h`, `include/game.h` | `ShipSpec`, `Ship`, `Board`, `Player`, `GameState` | Groups related fields and invariants into clean domain records (`Board` pairs `cells` with `ship_index` for `O(1)` hit lookup). |
| **2D Arrays** | `include/board.h`, `src/board.c` | `cells[BOARD_SIZE][BOARD_SIZE]`, `ship_index[BOARD_SIZE][BOARD_SIZE]` | Contiguous row-major `10×10` matrices representing grid state and fleet ownership (`NO_SHIP` or `0..4`). |
| **Pointers & Out-Params** | `include/game.h`, `src/game.c`, `src/input.c` | `game_fire_shot(..., int *sunk_ship_idx)`, `input_parse_coord(const char *str, int *out_row, int *out_col)` | Mutates caller-owned structs/outputs in place; `const` pointers enforce read-only contracts on inspection functions. |
| **Dynamic Memory (`calloc`/`free`)** | `src/game.c`, `src/main.c` | `game_create()`, `game_destroy()`, `main()` | Allocates zero-initialized `GameState` on the heap, checks `NULL`, and frees deterministically on every exit path (verified 0 leaks). |
| **Strings & Pointer Parsing** | `src/input.c`, `src/ship.c` | `input_read_line()`, `input_parse_coord()`, `ship_init()` | Uses `fgets()`, `snprintf()`, `<ctype.h>` (`isspace`, `toupper`, `isdigit`), and `const char *p` traversal with line draining. |
| **Static Internal Linkage** | `src/ship.c`, `src/board.c`, `src/game.c`, `src/input.c`, `src/ui.c`, `src/main.c` | `STANDARD_FLEET`, `orientation_delta()`, `opponent_index()`, `drain_stdin_line()`, `print_cell()` | Encapsulates file-private tables and helpers so internal implementation details do not pollute the global linker namespace. |
| **Modular Headers** | `include/*.h` | `ship.h`, `board.h`, `game.h`, `input.h`, `ui.h` | Separates public API contracts (declarations + Doxygen comments) from private `.c` implementations. |

---

## 5. Build, Test, and Run Instructions

### Prerequisites
- macOS with **Ghostty** terminal (UTF-8 locale enabled for `🔥` U+1F525 rendering)
- Apple Clang 21.0.0 and GNU Make (`clang --version`, `make --version`)

### Commands
```sh
# 1. Build the game binary (-std=c17 -Wall -Wextra -Werror)
make

# 2. Build and execute the assertion-based unit test suite
make test

# 3. Launch the interactive two-player hot-seat game
make run

# 4. Remove build artifacts and binaries
make clean
```

---

## 6. Sample Terminal Transcript (Observed Run)

During placement, invalid coordinates or overlapping placements print an error and re-prompt. After each shot, the active player sees the updated tracking layout (2-column aligned cells so double-width `🔥` and grey `X ` stay aligned under `A–J`) before pressing `Enter` to blank the screen:

```text
  ========================================
        PASS THE DEVICE TO PLAYER 2
  ========================================

  Press Enter to reveal your boards...
```

Final winning turn output (Turn 35 of scripted verification run):

```text
=== BATTLESHIP | Turn 35 | Player 1 ===
  Your ships afloat: 5/5   |   Enemy ships afloat: 0/5

  ENEMY TRACKING LAYOUT (Attacks)
     A B C D E F G H I J
   1 🔥🔥🔥🔥🔥. . . . . 
   2 🔥🔥🔥🔥. . . . . . 
   3 🔥🔥🔥. . . . . . . 
   4 🔥🔥🔥. . . . . . . 
   5 🔥🔥. . . . . . . . 
   6 . . . . . . . . . . 
   7 . . . . . . . . . . 
   8 . . . . . . . . . . 
   9 . . . . . . . . . . 
  10 . . . . . . . . . X 

  YOUR MAP (Own Fleet & Incoming Fire)
     A B C D E F G H I J
   1 S S S S S . . . . . 
   2 S S S S . . . . . . 
   3 S S S . . . . . . . 
   4 S S S . . . . . . . 
   5 S S . . . . . . . . 
   6 . . . . . . . . . . 
   7 . . . . . . . . . . 
   8 . . . . . . . . . . 
   9 . . . X X X X X X X 
  10 X X X X X X X X X X 

  Legend: . = Water/Unknown  S = Your Ship  X = Miss  🔥 = Hit

  Shot at B5: 🔥 HIT! You sank the Destroyer!

  ========================================
    VICTORY! Player 1 sunk all enemy ships!
    Completed in 35 turns.
  ========================================
```

---

## 7. Known Limitations

1. **Terminal Assumptions:** Assumes a UTF-8 ANSI-compatible terminal (Ghostty on macOS) where `🔥` (`U+1F525`) occupies 2 terminal columns and `CSI 2J / 3J / H` clears both the viewport and scrollback buffer.
2. **No Save/Load or Undo:** Match state lives only in heap memory for the active session (`GameState`); exiting mid-game or hitting `EOF` ends the match cleanly without persistence.
3. **Human-vs-Human Only:** No AI opponent or network socket play is included, by design for the hot-seat pair project scope.
4. **Fixed Ruleset:** Uses standard `10×10` dimensions, the classic 5-ship fleet, and strict turn alternation (no extra turn on hit).
