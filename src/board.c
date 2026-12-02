/**
 * @file board.c
 * @brief Author 1 — 10x10 grid management, bounds checks, and ship placement.
 */

#include "board.h"
#include <stddef.h>

/**
 * Internal helper computing step deltas (dr, dc) for a given Orientation.
 * Static internal linkage prevents namespace pollution outside board.c.
 */
static void orientation_delta(Orientation orient, int *dr, int *dc) {
    if (orient == ORIENT_VERTICAL) {
        *dr = 1;
        *dc = 0;
    } else {
        *dr = 0;
        *dc = 1;
    }
}

void board_init(Board *board) {
    if (board == NULL) {
        return;
    }
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            board->cells[r][c] = CELL_EMPTY;
            board->ship_index[r][c] = NO_SHIP;
        }
    }
}

bool board_in_bounds(int row, int col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

bool board_can_place(const Board *board, int row, int col, int length, Orientation orient) {
    if (board == NULL || length <= 0) {
        return false;
    }

    int dr = 0;
    int dc = 0;
    orientation_delta(orient, &dr, &dc);

    for (int i = 0; i < length; i++) {
        int r = row + i * dr;
        int c = col + i * dc;
        if (!board_in_bounds(r, c)) {
            return false;
        }
        if (board->cells[r][c] != CELL_EMPTY) {
            return false; /* Overlaps an existing ship */
        }
    }
    return true;
}

bool board_place_ship(Board *board, int ship_idx, Ship *ship,
                      int row, int col, Orientation orient) {
    if (board == NULL || ship == NULL) {
        return false;
    }
    if (ship_idx < 0 || ship_idx >= FLEET_SIZE) {
        return false;
    }
    if (!board_can_place(board, row, col, ship->length, orient)) {
        return false;
    }

    int dr = 0;
    int dc = 0;
    orientation_delta(orient, &dr, &dc);

    for (int i = 0; i < ship->length; i++) {
        int r = row + i * dr;
        int c = col + i * dc;
        board->cells[r][c] = CELL_SHIP;
        board->ship_index[r][c] = ship_idx;
    }
    ship_place(ship, row, col, orient);
    return true;
}

CellState board_get_cell(const Board *board, int row, int col) {
    if (board == NULL || !board_in_bounds(row, col)) {
        return CELL_EMPTY;
    }
    return board->cells[row][col];
}
