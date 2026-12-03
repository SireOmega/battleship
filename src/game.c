/**
 * @file game.c
 * @brief Author 1 — Match lifecycle, shot resolution, and victory detection.
 */

#include "game.h"
#include <stdio.h>
#include <stdlib.h>

/**
 * Internal helper returning the opponent's player index (0 <-> 1).
 */
static int opponent_index(int player_idx) {
    /* Toggle between player 0 and player 1. */
    return (player_idx == 0) ? 1 : 0;
}

/**
 * Internal helper initializing a single Player's board and 5-ship fleet.
 */
static void init_player(Player *player, int id) {
    /* Assign 1-based ID and formatted display label ("Player 1" / "Player 2"). */
    player->id = id;
    snprintf(player->name, sizeof(player->name), "Player %d", id);

    /* Reset the player's 10x10 grid and set afloat ship counter to full fleet size. */
    board_init(&player->board);
    player->ships_remaining = FLEET_SIZE;

    /* Populate each fleet slot from the standard Battleship ship specification table. */
    for (int i = 0; i < FLEET_SIZE; i++) {
        ShipSpec spec = ship_get_spec(i);
        ship_init(&player->fleet[i], spec.name, spec.length);
    }
}

/*
 * Allocates a GameState on the heap and initializes both players and match metadata.
 */
GameState *game_create(void) {
    /* Zero-initialize heap block before populating players and boards. */
    GameState *state = calloc(1, sizeof(GameState));
    if (state == NULL) {
        return NULL;
    }

    /* Populate initial boards, fleets, and turn counters. */
    game_init(state);
    return state;
}

/*
 * Releases heap memory allocated by game_create(); safe to call with NULL.
 */
void game_destroy(GameState *state) {
    free(state);
}

/*
 * Resets an existing GameState in place for a fresh two-player match.
 */
void game_init(GameState *state) {
    /* Ignore NULL state pointers safely. */
    if (state == NULL) {
        return;
    }

    /* Initialize both players with 1-based display IDs (1 and 2). */
    for (int p = 0; p < NUM_PLAYERS; p++) {
        init_player(&state->players[p], p + 1);
    }

    /* Player 1 (index 0) starts on turn 1 with no winner yet. */
    state->current_player = 0;
    state->turn_number = 1;
    state->game_over = false;
    state->winner_index = -1;
}

/*
 * Places one of a player's fleet ships onto their board after validating indices.
 */
bool game_place_player_ship(GameState *state, int player_idx, int ship_idx,
                            int row, int col, Orientation orient) {
    /* Reject NULL state or out-of-range player/fleet indices. */
    if (state == NULL || player_idx < 0 || player_idx >= NUM_PLAYERS) {
        return false;
    }
    if (ship_idx < 0 || ship_idx >= FLEET_SIZE) {
        return false;
    }

    /* Delegate bounds/overlap checks and grid updates to board_place_ship(). */
    Player *player = &state->players[player_idx];
    return board_place_ship(&player->board, ship_idx, &player->fleet[ship_idx],
                            row, col, orient);
}

/*
 * Resolves a single attack fired by attacker_idx at (row, col) on the opponent's board.
 * Updates cell state, ship damage, remaining fleet counts, and victory state.
 */
ShotOutcome game_fire_shot(GameState *state, int attacker_idx, int row, int col,
                           int *sunk_ship_idx) {
    /* Default optional out-parameter to NO_SHIP unless a ship is sunk below. */
    if (sunk_ship_idx != NULL) {
        *sunk_ship_idx = NO_SHIP;
    }

    /* Validate game state, active match status, attacker index, and grid bounds. */
    if (state == NULL || state->game_over) {
        return SHOT_INVALID;
    }
    if (attacker_idx < 0 || attacker_idx >= NUM_PLAYERS) {
        return SHOT_INVALID;
    }
    if (!board_in_bounds(row, col)) {
        return SHOT_INVALID;
    }

    /* Look up the defending opponent and inspect the targeted cell. */
    Player *defender = &state->players[opponent_index(attacker_idx)];
    CellState target_cell = defender->board.cells[row][col];

    /* Prevent re-firing at cells that were already attacked earlier. */
    if (target_cell == CELL_MISS || target_cell == CELL_HIT) {
        return SHOT_ALREADY_TRIED;
    }

    /* Empty water becomes a miss marker. */
    if (target_cell == CELL_EMPTY) {
        defender->board.cells[row][col] = CELL_MISS;
        return SHOT_MISS;
    }

    /* Cell contains an unhit ship segment (CELL_SHIP): mark it hit and locate the ship. */
    defender->board.cells[row][col] = CELL_HIT;
    int ship_idx = defender->board.ship_index[row][col];

    /* Update hit counter on the targeted ship and handle sinking / defeat transitions. */
    if (ship_idx >= 0 && ship_idx < FLEET_SIZE) {
        bool just_sunk = ship_register_hit(&defender->fleet[ship_idx]);
        if (just_sunk) {
            defender->ships_remaining--;
            if (sunk_ship_idx != NULL) {
                *sunk_ship_idx = ship_idx;
            }
            /* End the match immediately if the defender has lost their final ship. */
            if (game_is_player_defeated(defender)) {
                state->game_over = true;
                state->winner_index = attacker_idx;
            }
            return SHOT_SUNK;
        }
    }

    /* Ship took damage but still has unhit segments remaining. */
    return SHOT_HIT;
}

/*
 * Returns true once a player has zero ships remaining afloat.
 */
bool game_is_player_defeated(const Player *player) {
    if (player == NULL) {
        return false;
    }
    return player->ships_remaining <= 0;
}

/*
 * Switches control to the other player and increments the turn counter,
 * provided the match has not already ended.
 */
void game_advance_turn(GameState *state) {
    /* Do not advance turns if state is invalid or a winner has been decided. */
    if (state == NULL || state->game_over) {
        return;
    }

    /* Flip active player (0 <-> 1) and increment 1-based turn number. */
    state->current_player = opponent_index(state->current_player);
    state->turn_number++;
}

/*
 * Returns a read-only pointer to the player whose turn is currently active.
 */
const Player *game_get_active_player(const GameState *state) {
    if (state == NULL) {
        return NULL;
    }
    return &state->players[state->current_player];
}

/*
 * Returns a read-only pointer to the defending opponent of the active player.
 */
const Player *game_get_opponent(const GameState *state) {
    if (state == NULL) {
        return NULL;
    }
    return &state->players[opponent_index(state->current_player)];
}
