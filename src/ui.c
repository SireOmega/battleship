/**
 * @file ui.c
 * @brief Author 2 — Ghostty-compatible ANSI terminal board rendering and handoff views.
 */

#include "ui.h"
#include <stdio.h>

/**
 * Internal helper rendering one cell across exactly 2 terminal columns
 * so double-width U+1F525 (fire emoji) keeps column headers A-J aligned.
 */
static void print_cell(CellState cell, bool hide_ships) {
    switch (cell) {
        case CELL_HIT:
            fputs(UI_HIT_EMOJI, stdout);
            break;
        case CELL_MISS:
            printf("%s ", ANSI_GREY_MISS);
            break;
        case CELL_SHIP:
            fputs(hide_ships ? ". " : "S ", stdout);
            break;
        case CELL_EMPTY:
        default:
            fputs(". ", stdout);
            break;
    }
}

void ui_clear_screen(void) {
    fputs(ANSI_CLEAR_SCREEN, stdout);
    fflush(stdout);
}

void ui_show_handoff(int next_player_number) {
    ui_clear_screen();
    printf("\n\n");
    printf("  ========================================\n");
    printf("        PASS THE DEVICE TO PLAYER %d\n", next_player_number);
    printf("  ========================================\n\n");
    printf("  Press Enter to reveal your boards...");
    fflush(stdout);
}

void ui_render_board(const Board *board, bool hide_ships) {
    if (board == NULL) {
        return;
    }

    puts("     A B C D E F G H I J");
    for (int r = 0; r < BOARD_SIZE; r++) {
        printf("  %2d ", r + 1);
        for (int c = 0; c < BOARD_SIZE; c++) {
            print_cell(board_get_cell(board, r, c), hide_ships);
        }
        putchar('\n');
    }
}

void ui_render_player_views(const Player *active, const Player *opponent, int turn_number) {
    if (active == NULL || opponent == NULL) {
        return;
    }

    ui_clear_screen();
    printf("%s%s=== BATTLESHIP | Turn %d | %s ===%s\n",
           ANSI_BOLD, ANSI_CYAN, turn_number, active->name, ANSI_RESET);
    printf("  Your ships afloat: %d/%d   |   Enemy ships afloat: %d/%d\n\n",
           active->ships_remaining, FLEET_SIZE,
           opponent->ships_remaining, FLEET_SIZE);

    printf("%s  ENEMY TRACKING LAYOUT (Attacks)%s\n", ANSI_BOLD, ANSI_RESET);
    ui_render_board(&opponent->board, true);
    putchar('\n');

    printf("%s  YOUR MAP (Own Fleet & Incoming Fire)%s\n", ANSI_BOLD, ANSI_RESET);
    ui_render_board(&active->board, false);
    putchar('\n');

    printf("  Legend: . = Water/Unknown  S = Your Ship  %s = Miss  %s = Hit\n\n",
           ANSI_GREY_MISS, UI_HIT_EMOJI);
}

void ui_render_placement_board(const Player *player) {
    if (player == NULL) {
        return;
    }

    printf("\n%s  %s — Current Fleet Layout%s\n", ANSI_BOLD, player->name, ANSI_RESET);
    ui_render_board(&player->board, false);
    putchar('\n');
}

void ui_print_shot_feedback(ShotOutcome outcome, int row, int col, const char *sunk_ship_name) {
    char col_letter = (char)('A' + col);
    int row_num = row + 1;

    switch (outcome) {
        case SHOT_MISS:
            printf("  Shot at %c%d: MISS (%s).\n", col_letter, row_num, ANSI_GREY_MISS);
            break;
        case SHOT_HIT:
            printf("  Shot at %c%d: %s HIT!\n", col_letter, row_num, UI_HIT_EMOJI);
            break;
        case SHOT_SUNK:
            printf("  Shot at %c%d: %s HIT! %sYou sank the %s!%s\n",
                   col_letter, row_num, UI_HIT_EMOJI, ANSI_RED,
                   (sunk_ship_name != NULL) ? sunk_ship_name : "ship", ANSI_RESET);
            break;
        case SHOT_ALREADY_TRIED:
            printf("  Already targeted %c%d. Choose a different cell.\n", col_letter, row_num);
            break;
        case SHOT_INVALID:
        default:
            puts("  Invalid shot target.");
            break;
    }
}

void ui_print_winner(const Player *winner, int total_turns) {
    if (winner == NULL) {
        return;
    }

    printf("\n%s%s  ========================================\n", ANSI_BOLD, ANSI_GREEN);
    printf("    VICTORY! %s sunk all enemy ships!\n", winner->name);
    printf("    Completed in %d turns.\n", total_turns);
    printf("  ========================================%s\n\n", ANSI_RESET);
}
