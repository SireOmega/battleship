/**
 * @file game.h
 * @brief Author 1 — Two-player Battleship game state, turns, and shot resolution.
 *
 * Manages heap allocation of GameState, player initialization, attack logic,
 * fleet-sunk victory detection, and strict turn alternation.
 */

/* Include guard prevents double-inclusion of game.h within a translation unit. */
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "board.h"
#include "ship.h"

/* --------------------------------------------------------------------------
 * Match Configuration Constants
 * -------------------------------------------------------------------------- */

/** Number of human players in a hot-seat match. */
#define NUM_PLAYERS 2

/** Maximum length (including NUL terminator) of a player's label. */
#define PLAYER_NAME_MAX 16

/* --------------------------------------------------------------------------
 * Shot Outcome & Player/Match State Types
 * -------------------------------------------------------------------------- */

/**
 * @enum ShotOutcome
 * @brief Result returned by game_fire_shot() for a single coordinate attack.
 */
typedef enum ShotOutcome {
    SHOT_INVALID = 0,   /**< Coordinates out of bounds or invalid state */
    SHOT_ALREADY_TRIED, /**< Cell was already targeted earlier in the match */
    SHOT_MISS,          /**< Empty water hit; marked as CELL_MISS */
    SHOT_HIT,           /**< Enemy ship damaged but still afloat; marked CELL_HIT */
    SHOT_SUNK           /**< Final unhit segment of an enemy ship destroyed */
} ShotOutcome;

/**
 * @struct Player
 * @brief Encapsulates one player's board, 5-ship fleet, and remaining ship count.
 */
typedef struct Player {
    int id;                       /**< 1-based player number (1 or 2) */
    char name[PLAYER_NAME_MAX];   /**< Display label ("Player 1" / "Player 2") */
    Board board;                  /**< Player's own grid receiving opponent's shots */
    Ship fleet[FLEET_SIZE];       /**< Player's 5 ships */
    int ships_remaining;          /**< Count of afloat ships (5 down to 0) */
} Player;

/**
 * @struct GameState
 * @brief Top-level match state allocated on the heap for the duration of play.
 */
typedef struct GameState {
    Player players[NUM_PLAYERS]; /**< Both players: index 0 = Player 1, 1 = Player 2 */
    int current_player;          /**< Active player index (0 or 1) */
    int turn_number;             /**< 1-based turn counter incremented each valid shot */
    bool game_over;              /**< True once either player loses all 5 ships */
    int winner_index;            /**< Winning player index (0 or 1), or -1 while active */
} GameState;

/* --------------------------------------------------------------------------
 * Match Lifecycle, Placement & Combat API
 * -------------------------------------------------------------------------- */

/**
 * @brief Allocates and initializes a new GameState on the heap.
 * @return Pointer to initialized GameState, or NULL if allocation fails.
 *         Caller owns the pointer and must release it with game_destroy().
 */
GameState *game_create(void);

/**
 * @brief Frees a heap-allocated GameState safely (accepts NULL).
 * @param state Pointer returned by game_create().
 */
void game_destroy(GameState *state);

/**
 * @brief Initializes or resets a GameState struct in place.
 * @param state Non-NULL pointer to GameState.
 */
void game_init(GameState *state);

/**
 * @brief Attempts to place one ship from a player's fleet onto their board.
 * @param state      Non-NULL pointer to GameState.
 * @param player_idx Player index (0 or 1).
 * @param ship_idx   Fleet slot index (0..FLEET_SIZE-1).
 * @param row        Zero-based starting row.
 * @param col        Zero-based starting column.
 * @param orient     Horizontal or vertical orientation.
 * @return true if placement succeeded, false if parameters or position are invalid.
 */
bool game_place_player_ship(GameState *state, int player_idx, int ship_idx,
                            int row, int col, Orientation orient);

/**
 * @brief Resolves a shot fired by attacker_idx against the opponent's board.
 *
 * Updates the opponent's board cell, increments ship hits if hit, decrements
 * opponent ships_remaining if sunk, and sets game_over / winner_index if the
 * last enemy ship sinks.
 *
 * @param state         Non-NULL pointer to GameState.
 * @param attacker_idx  Attacking player index (0 or 1).
 * @param row           Zero-based target row.
 * @param col           Zero-based target column.
 * @param sunk_ship_idx Optional out-parameter receiving the sunk ship's fleet index
 *                      when returning SHOT_SUNK (set to NO_SHIP otherwise). May be NULL.
 * @return ShotOutcome indicating miss, hit, sunk, already tried, or invalid.
 */
ShotOutcome game_fire_shot(GameState *state, int attacker_idx, int row, int col,
                           int *sunk_ship_idx);

/**
 * @brief Checks whether all ships in a player's fleet have been sunk.
 * @param player Non-NULL pointer to const Player.
 * @return true if ships_remaining == 0, false otherwise.
 */
bool game_is_player_defeated(const Player *player);

/**
 * @brief Advances to the next player's turn and increments turn_number.
 * @param state Non-NULL pointer to GameState.
 */
void game_advance_turn(GameState *state);

/**
 * @brief Returns a read-only pointer to the active Player.
 * @param state Non-NULL pointer to const GameState.
 * @return Pointer to the active Player.
 */
const Player *game_get_active_player(const GameState *state);

/**
 * @brief Returns a read-only pointer to the inactive (defending) Player.
 * @param state Non-NULL pointer to const GameState.
 * @return Pointer to the opponent Player.
 */
const Player *game_get_opponent(const GameState *state);

#endif /* GAME_H */
