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
    /* Vertical ships step downward (+1 row per segment); horizontal ships step rightward (+1 col). */
    if (orient == ORIENT_VERTICAL) {
        *dr = 1;
        *dc = 0;
    } else {
        *dr = 0;
        *dc = 1;
    }
}

/*
 * Clears every cell on the 10x10 grid to empty water and detaches any ship ownership.
 */
void board_init(Board *board) {
    /* Guard against NULL board pointer. */
    if (board == NULL) {
        return;
    }

    /* Walk all rows and columns to establish the clean initial grid invariant. */
    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            board->cells[r][c] = CELL_EMPTY;
            board->ship_index[r][c] = NO_SHIP;
        }
    }
}

/*
 * Returns true if (row, col) falls within the 0..BOARD_SIZE-1 grid boundaries.
 */
bool board_in_bounds(int row, int col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

/*
 * Dry-run validator for ship placement: verifies all cells from (row, col)
 * along the chosen orientation stay in bounds and do not collide with other ships.
 */
bool board_can_place(const Board *board, int row, int col, int length, Orientation orient) {
    /* Reject NULL board or non-positive ship lengths. */
    if (board == NULL || length <= 0) {
        return false;
    }

    /* Compute per-segment row/column increments for the requested orientation. */
    int dr = 0;
    int dc = 0;
    orientation_delta(orient, &dr, &dc);

    /* Inspect every cell the ship would occupy before committing any state. */
    for (int i = 0; i < length; i++) {
        int r = row + i * dr;
        int c = col + i * dc;

        /* Fail if any segment extends past the 10x10 perimeter. */
        if (!board_in_bounds(r, c)) {
            return false;
        }

        /* Fail if any target cell is already occupied by another ship. */
        if (board->cells[r][c] != CELL_EMPTY) {
            return false; /* Overlaps an existing ship */
        }
    }

    /* All segments fit cleanly on empty water. */
    return true;
}

/*
 * Commits a ship onto the board grid and updates its Ship struct metadata.
 * Leaves both board and ship untouched if validation fails.
 */
bool board_place_ship(Board *board, int ship_idx, Ship *ship,
                      int row, int col, Orientation orient) {
    /* Validate pointers, fleet slot bounds, and geometric placement rules. */
    if (board == NULL || ship == NULL) {
        return false;
    }
    if (ship_idx < 0 || ship_idx >= FLEET_SIZE) {
        return false;
    }
    if (!board_can_place(board, row, col, ship->length, orient)) {
        return false;
    }

    /* Compute step deltas to walk the exact same cells checked above. */
    int dr = 0;
    int dc = 0;
    orientation_delta(orient, &dr, &dc);

    /* Mark each occupied cell as CELL_SHIP and record its owning fleet index. */
    for (int i = 0; i < ship->length; i++) {
        int r = row + i * dr;
        int c = col + i * dc;
        board->cells[r][c] = CELL_SHIP;
        board->ship_index[r][c] = ship_idx;
    }

    /* Synchronize the Ship struct's own coordinate and orientation fields. */
    ship_place(ship, row, col, orient);
    return true;
}

/*
 * Bounds-checked accessor for reading a cell's state; returns CELL_EMPTY if invalid.
 */
CellState board_get_cell(const Board *board, int row, int col) {
    /* Return safe default when board is NULL or coordinates are out of range. */
    if (board == NULL || !board_in_bounds(row, col)) {
        return CELL_EMPTY;
    }

    /* Return the stored CellState at (row, col). */
    return board->cells[row][col];
}
