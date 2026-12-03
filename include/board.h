/**
 * @file board.h
 * @brief Author 1 — 10x10 Battleship grid representation and placement rules.
 *
 * Separates cell state (empty, ship, miss, hit) from ship-slot ownership
 * so hit resolution can locate the exact Ship struct in O(1) time.
 */

/* Include guard prevents double-inclusion of board.h within a translation unit. */
#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include "ship.h"

/* --------------------------------------------------------------------------
 * Grid Dimension & Sentinel Constants
 * -------------------------------------------------------------------------- */

/** Dimension of the square Battleship grid (10x10: rows 1-10, cols A-J). */
#define BOARD_SIZE 10

/** Sentinel stored in Board::ship_index when no ship occupies a cell. */
#define NO_SHIP (-1)

/* --------------------------------------------------------------------------
 * Grid State & Board Representation
 * -------------------------------------------------------------------------- */

/**
 * @enum CellState
 * @brief Observable state of a single grid cell on a player's board.
 */
typedef enum CellState {
    CELL_EMPTY = 0, /**< Unoccupied water, never targeted */
    CELL_SHIP  = 1, /**< Occupied by an unhit segment of a ship */
    CELL_MISS  = 2, /**< Empty water targeted by an attack */
    CELL_HIT   = 3  /**< Ship segment targeted by an attack */
} CellState;

/**
 * @struct Board
 * @brief 10x10 game grid storing cell states and ship ownership indices.
 *
 * Invariants:
 *  - ship_index[r][c] == NO_SHIP iff cell has no ship (CELL_EMPTY or CELL_MISS).
 *  - 0 <= ship_index[r][c] < FLEET_SIZE iff cell belongs to fleet[ship_index[r][c]].
 */
typedef struct Board {
    CellState cells[BOARD_SIZE][BOARD_SIZE];  /**< Visual/logical state per cell */
    int ship_index[BOARD_SIZE][BOARD_SIZE];   /**< Index into Player::fleet, or NO_SHIP */
} Board;

/* --------------------------------------------------------------------------
 * Board Initialization, Validation & Placement API
 * -------------------------------------------------------------------------- */

/**
 * @brief Resets all cells to CELL_EMPTY and ship_index entries to NO_SHIP.
 * @param board Non-NULL pointer to Board to initialize.
 */
void board_init(Board *board);

/**
 * @brief Checks whether (row, col) lies within [0, BOARD_SIZE - 1].
 * @param row Zero-based row index.
 * @param col Zero-based column index.
 * @return true if in bounds, false otherwise.
 */
bool board_in_bounds(int row, int col);

/**
 * @brief Validates whether a ship of given length can be placed without
 *        exceeding board bounds or overlapping existing ships.
 * @param board  Non-NULL pointer to const Board.
 * @param row    Starting zero-based row.
 * @param col    Starting zero-based column.
 * @param length Number of cells the ship occupies.
 * @param orient Horizontal or vertical orientation.
 * @return true if placement is valid, false otherwise.
 */
bool board_can_place(const Board *board, int row, int col, int length, Orientation orient);

/**
 * @brief Places a ship onto the board after verifying bounds and non-overlap.
 * @param board    Non-NULL pointer to Board.
 * @param ship_idx Fleet index (0..FLEET_SIZE-1) to record in ship_index[][].
 * @param ship     Non-NULL pointer to Ship struct to update with coordinates.
 * @param row      Starting zero-based row.
 * @param col      Starting zero-based column.
 * @param orient   Placement orientation.
 * @return true if placed successfully, false if invalid (leaves board unchanged).
 */
bool board_place_ship(Board *board, int ship_idx, Ship *ship,
                      int row, int col, Orientation orient);

/**
 * @brief Safely retrieves the CellState at (row, col).
 * @param board Non-NULL pointer to const Board.
 * @param row   Zero-based row.
 * @param col   Zero-based column.
 * @return CellState at (row, col), or CELL_EMPTY if out of bounds.
 */
CellState board_get_cell(const Board *board, int row, int col);

#endif /* BOARD_H */
