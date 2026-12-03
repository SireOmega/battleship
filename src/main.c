/**
 * @file main.c
 * @brief Author 2 — Hot-seat Battleship state machine and heap lifecycle driver.
 *
 * Orchestrates:
 *   1. Heap allocation of GameState via game_create()
 *   2. Player 1 manual placement -> blank handoff ("PASS THE DEVICE TO PLAYER 2")
 *   3. Player 2 manual placement -> blank handoff ("PASS THE DEVICE TO PLAYER 1")
 *   4. Alternating attack turns with Enter-acknowledged screen blanking
 *   5. Deterministic cleanup via game_destroy()
 */

#include <stdbool.h>
#include <stdio.h>
#include "game.h"
#include "input.h"
#include "ship.h"
#include "ui.h"

/**
 * Prompts a single player to manually place all FLEET_SIZE ships.
 * Returns false if stdin reaches EOF before placement completes.
 */
static bool run_placement_phase(GameState *game, int player_idx) {
    Player *player = &game->players[player_idx];

    /* Clear screen and display placement instructions for the current player. */
    ui_clear_screen();
    printf("%s%s=== %s: MANUAL SHIP PLACEMENT ===%s\n",
           ANSI_BOLD, ANSI_CYAN, player->name, ANSI_RESET);
    puts("  Grid: Columns A-J, Rows 1-10. Orientations: H (horizontal) or V (vertical).");

    /* Iterate through all 5 standard ships in descending size order. */
    for (int ship_idx = 0; ship_idx < FLEET_SIZE; ship_idx++) {
        ShipSpec spec = ship_get_spec(ship_idx);
        bool placed = false;

        /* Repeat until the user provides a valid, non-overlapping placement. */
        while (!placed) {
            int row = 0;
            int col = 0;
            Orientation orient = ORIENT_HORIZONTAL;

            /* Show updated board before prompting for the next ship's position. */
            ui_render_placement_board(player);
            printf("  Placing %s (length %d):\n", spec.name, spec.length);

            /* Read starting coordinate and orientation; abort on EOF. */
            if (!input_prompt_coord("    Start coordinate (e.g., A1): ", &row, &col)) {
                return false;
            }
            if (!input_prompt_orientation("    Orientation (H/V): ", &orient)) {
                return false;
            }

            /* Attempt placement; display error and retry if out of bounds or overlapping. */
            if (game_place_player_ship(game, player_idx, ship_idx, row, col, orient)) {
                placed = true;
            } else {
                puts("\n  Error: Placement goes out of bounds or overlaps another ship. Try again.");
            }
        }
    }

    /* Show final fleet confirmation and wait for Enter before blanking for handoff. */
    ui_clear_screen();
    printf("%s%s=== %s: FLEET READY ===%s\n", ANSI_BOLD, ANSI_GREEN, player->name, ANSI_RESET);
    ui_render_placement_board(player);
    return input_wait_enter("  All 5 ships placed! Press Enter to clear screen and pass the device...");
}

/**
 * Executes the alternating turn-based attack phase until one fleet is sunk or EOF.
 */
static void run_attack_phase(GameState *game) {
    /* Main combat loop: continues until one player's fleet is completely sunk. */
    while (!game->game_over) {
        const Player *active = game_get_active_player(game);
        const Player *opponent = game_get_opponent(game);

        /* Render the active player's HUD (masked enemy board + own fleet). */
        ui_render_player_views(active, opponent, game->turn_number);

        int row = 0;
        int col = 0;
        int sunk_idx = NO_SHIP;
        ShotOutcome outcome = SHOT_INVALID;

        /* Prompt for target coordinates until a fresh, valid cell is fired upon. */
        for (;;) {
            if (!input_prompt_coord("  Enter attack coordinate (e.g., B7): ", &row, &col)) {
                return;
            }

            outcome = game_fire_shot(game, game->current_player, row, col, &sunk_idx);
            if (outcome == SHOT_ALREADY_TRIED) {
                ui_print_shot_feedback(outcome, row, col, NULL);
                continue;
            }
            if (outcome == SHOT_INVALID) {
                ui_print_shot_feedback(outcome, row, col, NULL);
                continue;
            }
            break;
        }

        /* Re-render immediately so active player sees updated tracking grid and shot feedback. */
        ui_render_player_views(active, opponent, game->turn_number);
        const char *sunk_name = (outcome == SHOT_SUNK && sunk_idx >= 0 && sunk_idx < FLEET_SIZE)
                                ? opponent->fleet[sunk_idx].name
                                : NULL;
        ui_print_shot_feedback(outcome, row, col, sunk_name);

        /* If this shot sank the final enemy ship, announce the winner and exit loop. */
        if (game->game_over) {
            ui_print_winner(&game->players[game->winner_index], game->turn_number);
            break;
        }

        /* Pause so the active player can read their shot result before clearing. */
        if (!input_wait_enter("\n  Press Enter to clear screen and hand off turn...")) {
            return;
        }

        /* Advance turn state, blank the screen, and wait for the next player. */
        game_advance_turn(game);
        ui_show_handoff(game->current_player + 1);
        if (!input_wait_enter(NULL)) {
            return;
        }
    }
}

/*
 * Program entry point: allocates match state, runs both placement phases and
 * the alternating attack phase, and guarantees cleanup before exiting.
 */
int main(void) {
    /* Allocate and initialize GameState on the heap. */
    GameState *game = game_create();
    if (game == NULL) {
        fprintf(stderr, "Fatal: failed to allocate GameState memory.\n");
        return 1;
    }

    /* Phase 1: Player 1 places all 5 ships. */
    if (!run_placement_phase(game, 0)) {
        game_destroy(game);
        return 0;
    }

    /* Handoff screen between Player 1 placement and Player 2 placement. */
    ui_show_handoff(2);
    if (!input_wait_enter(NULL)) {
        game_destroy(game);
        return 0;
    }

    /* Phase 2: Player 2 places all 5 ships. */
    if (!run_placement_phase(game, 1)) {
        game_destroy(game);
        return 0;
    }

    /* Handoff screen returning control to Player 1 for Turn 1 of combat. */
    ui_show_handoff(1);
    if (!input_wait_enter(NULL)) {
        game_destroy(game);
        return 0;
    }

    /* Phase 3: Alternating attack turns until victory or EOF. */
    run_attack_phase(game);

    /* Free heap-allocated match state deterministically. */
    game_destroy(game);
    return 0;
}
