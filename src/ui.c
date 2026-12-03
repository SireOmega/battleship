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
    /* Each branch emits exactly 2 display columns to keep the grid aligned. */
    switch (cell) {
        case CELL_HIT:
            /* Double-width fire emoji occupies 2 columns without a trailing space. */
            fputs(UI_HIT_EMOJI, stdout);
            break;
        case CELL_MISS:
            /* Grey 'X' (1 column) followed by 1 space = 2 columns total. */
            printf("%s ", ANSI_GREY_MISS);
            break;
        case CELL_SHIP:
            /* Mask unhit ships on the opponent's tracking board when hide_ships is true. */
            fputs(hide_ships ? ". " : "S ", stdout);
            break;
        case CELL_EMPTY:
        default:
            /* Unexplored water renders as a dot plus trailing space. */
            fputs(". ", stdout);
            break;
    }
}

/*
 * Sends ANSI CSI sequences to clear the visible screen, wipe scrollback,
 * and home the cursor so previous players' boards cannot be scrolled back.
 */
void ui_clear_screen(void) {
    fputs(ANSI_CLEAR_SCREEN, stdout);
    fflush(stdout);
}

/*
 * Displays a blanked privacy screen instructing players to pass the device
 * before revealing the next player's boards.
 */
void ui_show_handoff(int next_player_number) {
    /* Clear any prior player's boards from screen and scrollback first. */
    ui_clear_screen();

    /* Print centered handoff banner and prompt for Enter confirmation. */
    printf("\n\n");
    printf("  ========================================\n");
    printf("        PASS THE DEVICE TO PLAYER %d\n", next_player_number);
    printf("  ========================================\n\n");
    printf("  Press Enter to reveal your boards...");
    fflush(stdout);
}

/*
 * Prints a 10x10 Battleship grid with A-J column headers and 1-10 row numbers.
 */
void ui_render_board(const Board *board, bool hide_ships) {
    /* Guard against NULL board pointer. */
    if (board == NULL) {
        return;
    }

    /* Print column header row aligned with 2-column cells. */
    puts("     A B C D E F G H I J");

    /* Render each row with 2-digit right-aligned 1-based row label. */
    for (int r = 0; r < BOARD_SIZE; r++) {
        printf("  %2d ", r + 1);
        for (int c = 0; c < BOARD_SIZE; c++) {
            print_cell(board_get_cell(board, r, c), hide_ships);
        }
        putchar('\n');
    }
}

/*
 * Renders the full turn HUD for the active player: turn header, fleet counts,
 * masked enemy tracking board, unmasked own board, and symbol legend.
 */
void ui_render_player_views(const Player *active, const Player *opponent, int turn_number) {
    /* Validate required player pointers. */
    if (active == NULL || opponent == NULL) {
        return;
    }

    /* Clear screen and print turn banner with afloat ship counts. */
    ui_clear_screen();
    printf("%s%s=== BATTLESHIP | Turn %d | %s ===%s\n",
           ANSI_BOLD, ANSI_CYAN, turn_number, active->name, ANSI_RESET);
    printf("  Your ships afloat: %d/%d   |   Enemy ships afloat: %d/%d\n\n",
           active->ships_remaining, FLEET_SIZE,
           opponent->ships_remaining, FLEET_SIZE);

    /* Top grid: opponent's board with unhit ships hidden (fog of war). */
    printf("%s  ENEMY TRACKING LAYOUT (Attacks)%s\n", ANSI_BOLD, ANSI_RESET);
    ui_render_board(&opponent->board, true);
    putchar('\n');

    /* Bottom grid: active player's own board showing all ships and incoming hits. */
    printf("%s  YOUR MAP (Own Fleet & Incoming Fire)%s\n", ANSI_BOLD, ANSI_RESET);
    ui_render_board(&active->board, false);
    putchar('\n');

    /* Print symbol legend at the bottom of the HUD. */
    printf("  Legend: . = Water/Unknown  S = Your Ship  %s = Miss  %s = Hit\n\n",
           ANSI_GREY_MISS, UI_HIT_EMOJI);
}

/*
 * Displays the player's current fleet layout during the manual placement phase.
 */
void ui_render_placement_board(const Player *player) {
    if (player == NULL) {
        return;
    }

    /* Render the player's own board with ships visible. */
    printf("\n%s  %s — Current Fleet Layout%s\n", ANSI_BOLD, player->name, ANSI_RESET);
    ui_render_board(&player->board, false);
    putchar('\n');
}

/*
 * Prints human-readable feedback for the outcome of a single shot at (row, col).
 */
void ui_print_shot_feedback(ShotOutcome outcome, int row, int col, const char *sunk_ship_name) {
    /* Convert zero-based (row, col) back into user-facing notation (e.g., "B7"). */
    char col_letter = (char)('A' + col);
    int row_num = row + 1;

    /* Format outcome-specific status message. */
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

/*
 * Prints the final victory banner once a player sinks all enemy ships.
 */
void ui_print_winner(const Player *winner, int total_turns) {
    if (winner == NULL) {
        return;
    }

    /* Highlight victory announcement in bold green. */
    printf("\n%s%s  ========================================\n", ANSI_BOLD, ANSI_GREEN);
    printf("    VICTORY! %s sunk all enemy ships!\n", winner->name);
    printf("    Completed in %d turns.\n", total_turns);
    printf("  ========================================%s\n\n", ANSI_RESET);
}
