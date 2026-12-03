/**
 * @file test_core.c
 * @brief Assertion-based C17 unit test suite for Battleship core logic and input parsing.
 */

/* Ensure assert() stays active even in release/optimized builds (-O2). */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "board.h"
#include "game.h"
#include "input.h"
#include "ship.h"

/*
 * Verifies ship placement boundary checks, overlap rejection, and board invariants.
 */
static void test_ship_placement_bounds_and_overlap(void) {
    /* Allocate a fresh game instance for isolated test state. */
    GameState *game = game_create();
    assert(game != NULL);

    /* Out-of-bounds horizontal placement (Carrier length 5 at col G -> cols 6..10). */
    assert(!game_place_player_ship(game, 0, 0, 0, 6, ORIENT_HORIZONTAL));
    /* Out-of-bounds vertical placement (Battleship length 4 at row 8 -> rows 7..10). */
    assert(!game_place_player_ship(game, 0, 1, 7, 0, ORIENT_VERTICAL));
    /* Negative coordinates rejected. */
    assert(!game_place_player_ship(game, 0, 0, -1, 0, ORIENT_HORIZONTAL));

    /* Valid Carrier at A1 horizontal: (0,0)..(0,4). */
    assert(game_place_player_ship(game, 0, 0, 0, 0, ORIENT_HORIZONTAL));
    /* Overlapping Battleship vertical crossing C1 (0,2): must fail. */
    assert(!game_place_player_ship(game, 0, 1, 0, 2, ORIENT_VERTICAL));
    /* Non-overlapping Battleship vertical at A2 (1,0)..(4,0): must succeed. */
    assert(game_place_player_ship(game, 0, 1, 1, 0, ORIENT_VERTICAL));

    /* Verify cells and ship_index invariant on board. */
    assert(board_get_cell(&game->players[0].board, 0, 4) == CELL_SHIP);
    assert(game->players[0].board.ship_index[0][4] == 0);
    assert(board_get_cell(&game->players[0].board, 4, 0) == CELL_SHIP);
    assert(game->players[0].board.ship_index[4][0] == 1);
    assert(board_get_cell(&game->players[0].board, 0, 5) == CELL_EMPTY);

    /* Release heap memory allocated for this test case. */
    game_destroy(game);
}

/*
 * Verifies all ShotOutcome branches: miss, hit, sunk, already-tried, and invalid.
 */
static void test_attack_outcomes_and_already_tried(void) {
    /* Allocate a fresh game instance for attack resolution testing. */
    GameState *game = game_create();
    assert(game != NULL);

    /* Place Player 2's Destroyer (index 4, length 2) at J9 vertical -> (8,9) & (9,9). */
    assert(game_place_player_ship(game, 1, 4, 8, 9, ORIENT_VERTICAL));

    int sunk_idx = NO_SHIP;

    /* Miss on empty water A1 (0,0). */
    assert(game_fire_shot(game, 0, 0, 0, &sunk_idx) == SHOT_MISS);
    assert(sunk_idx == NO_SHIP);
    assert(board_get_cell(&game->players[1].board, 0, 0) == CELL_MISS);

    /* Re-targeting A1 returns SHOT_ALREADY_TRIED. */
    assert(game_fire_shot(game, 0, 0, 0, &sunk_idx) == SHOT_ALREADY_TRIED);

    /* First hit on Destroyer at J9 (8,9) returns SHOT_HIT. */
    assert(game_fire_shot(game, 0, 8, 9, &sunk_idx) == SHOT_HIT);
    assert(sunk_idx == NO_SHIP);
    assert(!game->players[1].fleet[4].is_sunk);

    /* Re-targeting hit cell J9 returns SHOT_ALREADY_TRIED. */
    assert(game_fire_shot(game, 0, 8, 9, &sunk_idx) == SHOT_ALREADY_TRIED);

    /* Second hit at J10 (9,9) sinks Destroyer and decrements ships_remaining. */
    assert(game_fire_shot(game, 0, 9, 9, &sunk_idx) == SHOT_SUNK);
    assert(sunk_idx == 4);
    assert(game->players[1].fleet[4].is_sunk);
    assert(game->players[1].ships_remaining == FLEET_SIZE - 1);

    /* Out-of-bounds target returns SHOT_INVALID. */
    assert(game_fire_shot(game, 0, 10, 0, &sunk_idx) == SHOT_INVALID);

    /* Clean up match state. */
    game_destroy(game);
}

/*
 * Verifies coordinate and orientation parsers on valid, empty, and malformed inputs.
 */
static void test_coordinate_and_orientation_parsing(void) {
    int row = -1;
    int col = -1;
    Orientation orient = ORIENT_HORIZONTAL;

    /* Valid coordinates (case-insensitive, surrounding whitespace). */
    assert(input_parse_coord("A1", &row, &col) == INPUT_OK && row == 0 && col == 0);
    assert(input_parse_coord("  b7 ", &row, &col) == INPUT_OK && row == 6 && col == 1);
    assert(input_parse_coord("j10", &row, &col) == INPUT_OK && row == 9 && col == 9);

    /* Invalid coordinates: empty, out-of-range column/row, or trailing/swapped tokens. */
    assert(input_parse_coord("", &row, &col) == INPUT_ERR_EMPTY);
    assert(input_parse_coord("   ", &row, &col) == INPUT_ERR_EMPTY);
    assert(input_parse_coord("K5", &row, &col) == INPUT_ERR_FORMAT);
    assert(input_parse_coord("A0", &row, &col) == INPUT_ERR_FORMAT);
    assert(input_parse_coord("A11", &row, &col) == INPUT_ERR_FORMAT);
    assert(input_parse_coord("A1x", &row, &col) == INPUT_ERR_FORMAT);
    assert(input_parse_coord("7B", &row, &col) == INPUT_ERR_FORMAT);

    /* Valid orientations (case-insensitive with optional padding). */
    assert(input_parse_orientation("h", &orient) == INPUT_OK && orient == ORIENT_HORIZONTAL);
    assert(input_parse_orientation(" V ", &orient) == INPUT_OK && orient == ORIENT_VERTICAL);

    /* Invalid orientations: empty, multi-char, or unrecognized letters. */
    assert(input_parse_orientation("", &orient) == INPUT_ERR_EMPTY);
    assert(input_parse_orientation("HV", &orient) == INPUT_ERR_FORMAT);
    assert(input_parse_orientation("X", &orient) == INPUT_ERR_FORMAT);
}

/*
 * Verifies turn alternation, sinking an entire 5-ship fleet, victory flags,
 * and post-game shot rejection.
 */
static void test_fleet_sunk_victory_and_turn_alternation(void) {
    GameState *game = game_create();
    assert(game != NULL);

    /* Place all 5 ships for Player 2 horizontally in rows 0..4 starting at col A. */
    for (int i = 0; i < FLEET_SIZE; i++) {
        assert(game_place_player_ship(game, 1, i, i, 0, ORIENT_HORIZONTAL));
    }
    /* Place at least 1 ship for Player 1 and verify initial turn state. */
    assert(game_place_player_ship(game, 0, 0, 0, 0, ORIENT_HORIZONTAL));
    assert(game->current_player == 0);
    assert(game->turn_number == 1);

    /* Test turn alternation between Player 1 (0) and Player 2 (1). */
    game_advance_turn(game);
    assert(game->current_player == 1);
    assert(game->turn_number == 2);
    game_advance_turn(game);
    assert(game->current_player == 0);
    assert(game->turn_number == 3);

    /* Sink all 5 ships belonging to Player 2 cell by cell. */
    for (int i = 0; i < FLEET_SIZE; i++) {
        int len = game->players[1].fleet[i].length;
        for (int c = 0; c < len; c++) {
            int sunk_idx = NO_SHIP;
            ShotOutcome out = game_fire_shot(game, 0, i, c, &sunk_idx);
            if (c < len - 1) {
                assert(out == SHOT_HIT);
            } else {
                assert(out == SHOT_SUNK);
                assert(sunk_idx == i);
            }
        }
    }

    /* Confirm defeat status, game_over flag, and winner_index are updated. */
    assert(game_is_player_defeated(&game->players[1]));
    assert(game->game_over);
    assert(game->winner_index == 0);

    /* Subsequent shots after game_over are rejected as SHOT_INVALID. */
    assert(game_fire_shot(game, 0, 9, 9, NULL) == SHOT_INVALID);

    game_destroy(game);
}

/*
 * Test runner entry point executing all unit test suites sequentially.
 */
int main(void) {
    test_ship_placement_bounds_and_overlap();
    test_attack_outcomes_and_already_tried();
    test_coordinate_and_orientation_parsing();
    test_fleet_sunk_victory_and_turn_alternation();

    puts("All unit tests in tests/test_core.c passed!");
    return 0;
}
