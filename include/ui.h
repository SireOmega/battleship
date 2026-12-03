/**
 * @file ui.h
 * @brief Author 2 — Minimal ANSI terminal renderer for Ghostty on macOS.
 *
 * Uses standard CSI escape sequences for screen/scrollback clearing, grey miss
 * markers (\x1b[90mX\x1b[0m), and double-width fire emoji (\xF0\x9F\x94\xA5)
 * aligned across 2-column grid cells.
 */

/* Include guard prevents double-inclusion of ui.h within a translation unit. */
#ifndef UI_H
#define UI_H

#include <stdbool.h>
#include "board.h"
#include "game.h"

/* --------------------------------------------------------------------------
 * ANSI Escape Sequences & Terminal Symbols
 * -------------------------------------------------------------------------- */

/** Clear visible screen, scrollback buffer, and move cursor to top-left (Ghostty/xterm). */
#define ANSI_CLEAR_SCREEN "\x1b[2J\x1b[3J\x1b[H"

/** Reset SGR text attributes. */
#define ANSI_RESET "\x1b[0m"

/** Bold attribute for headers and emphasis. */
#define ANSI_BOLD "\x1b[1m"

/** Cyan foreground for borders/banners. */
#define ANSI_CYAN "\x1b[36m"

/** Red foreground for warnings/sunk alerts. */
#define ANSI_RED "\x1b[31m"

/** Green foreground for victory/placement status. */
#define ANSI_GREEN "\x1b[32m"

/** ANSI bright-black (grey) 'X' marker for missed shots. */
#define ANSI_GREY_MISS "\x1b[90mX\x1b[0m"

/** UTF-8 encoded fire emoji U+1F525 (renders 2 terminal columns wide in Ghostty). */
#define UI_HIT_EMOJI "\xF0\x9F\x94\xA5"

/* --------------------------------------------------------------------------
 * Terminal Rendering & Feedback API
 * -------------------------------------------------------------------------- */

/**
 * @brief Clears the terminal viewport and scrollback buffer using ANSI CSI escapes.
 */
void ui_clear_screen(void);

/**
 * @brief Clears the screen completely (hiding all boards) and displays the
 *        hot-seat handoff prompt for the specified player (1 or 2).
 * @param next_player_number 1 for Player 1, 2 for Player 2.
 */
void ui_show_handoff(int next_player_number);

/**
 * @brief Renders a single 10x10 board with column headers A-J and rows 1-10.
 * @param board      Non-NULL pointer to const Board.
 * @param hide_ships If true, unhit CELL_SHIP cells render identically to water (". ").
 *                   If false, unhit CELL_SHIP cells render as "S ".
 */
void ui_render_board(const Board *board, bool hide_ships);

/**
 * @brief Clears the screen and displays the active player's turn header,
 *        own board (with ships visible), and enemy tracking board (unhit ships hidden).
 * @param active      Non-NULL pointer to the active Player.
 * @param opponent    Non-NULL pointer to the defending Player.
 * @param turn_number Current 1-based turn number.
 */
void ui_render_player_views(const Player *active, const Player *opponent, int turn_number);

/**
 * @brief Renders the active player's board during the manual placement phase.
 * @param player Non-NULL pointer to the Player currently placing ships.
 */
void ui_render_placement_board(const Player *player);

/**
 * @brief Prints one-line feedback describing the result of a fired shot.
 * @param outcome        Shot outcome returned by game_fire_shot().
 * @param row            Zero-based target row.
 * @param col            Zero-based target column.
 * @param sunk_ship_name Name of sunk ship if outcome == SHOT_SUNK, else NULL.
 */
void ui_print_shot_feedback(ShotOutcome outcome, int row, int col, const char *sunk_ship_name);

/**
 * @brief Prints the end-of-game victory banner announcing the winning player.
 * @param winner      Non-NULL pointer to the winning Player.
 * @param total_turns Total turns played in the match.
 */
void ui_print_winner(const Player *winner, int total_turns);

#endif /* UI_H */
