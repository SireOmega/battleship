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
    return (player_idx == 0) ? 1 : 0;
}

/**
 * Internal helper initializing a single Player's board and 5-ship fleet.
 */
static void init_player(Player *player, int id) {
    player->id = id;
    snprintf(player->name, sizeof(player->name), "Player %d", id);
    board_init(&player->board);
    player->ships_remaining = FLEET_SIZE;

    for (int i = 0; i < FLEET_SIZE; i++) {
        ShipSpec spec = ship_get_spec(i);
        ship_init(&player->fleet[i], spec.name, spec.length);
    }
}

GameState *game_create(void) {
    /* Zero-initialize heap block before populating players and boards. */
    GameState *state = calloc(1, sizeof(GameState));
    if (state == NULL) {
        return NULL;
    }
    game_init(state);
    return state;
}

void game_destroy(GameState *state) {
    free(state);
}

void game_init(GameState *state) {
    if (state == NULL) {
        return;
    }
    for (int p = 0; p < NUM_PLAYERS; p++) {
        init_player(&state->players[p], p + 1);
    }
    state->current_player = 0;
    state->turn_number = 1;
    state->game_over = false;
    state->winner_index = -1;
}

bool game_place_player_ship(GameState *state, int player_idx, int ship_idx,
                            int row, int col, Orientation orient) {
    if (state == NULL || player_idx < 0 || player_idx >= NUM_PLAYERS) {
        return false;
    }
    if (ship_idx < 0 || ship_idx >= FLEET_SIZE) {
        return false;
    }

    Player *player = &state->players[player_idx];
    return board_place_ship(&player->board, ship_idx, &player->fleet[ship_idx],
                            row, col, orient);
}

ShotOutcome game_fire_shot(GameState *state, int attacker_idx, int row, int col,
                           int *sunk_ship_idx) {
    if (sunk_ship_idx != NULL) {
        *sunk_ship_idx = NO_SHIP;
    }
    if (state == NULL || state->game_over) {
        return SHOT_INVALID;
    }
    if (attacker_idx < 0 || attacker_idx >= NUM_PLAYERS) {
        return SHOT_INVALID;
    }
    if (!board_in_bounds(row, col)) {
        return SHOT_INVALID;
    }

    Player *defender = &state->players[opponent_index(attacker_idx)];
    CellState target_cell = defender->board.cells[row][col];

    if (target_cell == CELL_MISS || target_cell == CELL_HIT) {
        return SHOT_ALREADY_TRIED;
    }

    if (target_cell == CELL_EMPTY) {
        defender->board.cells[row][col] = CELL_MISS;
        return SHOT_MISS;
    }

    /* Cell contains an unhit ship segment (CELL_SHIP). */
    defender->board.cells[row][col] = CELL_HIT;
    int ship_idx = defender->board.ship_index[row][col];

    if (ship_idx >= 0 && ship_idx < FLEET_SIZE) {
        bool just_sunk = ship_register_hit(&defender->fleet[ship_idx]);
        if (just_sunk) {
            defender->ships_remaining--;
            if (sunk_ship_idx != NULL) {
                *sunk_ship_idx = ship_idx;
            }
            if (game_is_player_defeated(defender)) {
                state->game_over = true;
                state->winner_index = attacker_idx;
            }
            return SHOT_SUNK;
        }
    }

    return SHOT_HIT;
}

bool game_is_player_defeated(const Player *player) {
    if (player == NULL) {
        return false;
    }
    return player->ships_remaining <= 0;
}

void game_advance_turn(GameState *state) {
    if (state == NULL || state->game_over) {
        return;
    }
    state->current_player = opponent_index(state->current_player);
    state->turn_number++;
}

const Player *game_get_active_player(const GameState *state) {
    if (state == NULL) {
        return NULL;
    }
    return &state->players[state->current_player];
}

const Player *game_get_opponent(const GameState *state) {
    if (state == NULL) {
        return NULL;
    }
    return &state->players[opponent_index(state->current_player)];
}
