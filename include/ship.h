/**
 * @file ship.h
 * @brief Author 1 — Ship data structures, orientation enum, and fleet metadata.
 *
 * Defines the standard 5-ship Battleship fleet and the Ship entity tracking
 * placement coordinates, orientation, hit count, and sunk status.
 */

/* Include guard prevents double-inclusion of ship.h within a translation unit. */
#ifndef SHIP_H
#define SHIP_H

#include <stdbool.h>

/* --------------------------------------------------------------------------
 * Fleet Configuration Constants
 * -------------------------------------------------------------------------- */

/** Number of ships in each player's standard Battleship fleet. */
#define FLEET_SIZE 5

/** Maximum length (including NUL terminator) of a ship's display name. */
#define SHIP_NAME_MAX 16

/* --------------------------------------------------------------------------
 * Data Types & Entities
 * -------------------------------------------------------------------------- */

/**
 * @enum Orientation
 * @brief Axis along which a ship extends from its origin (row, col).
 */
typedef enum Orientation {
    ORIENT_HORIZONTAL = 0, /**< Extends rightward: (row, col + i) */
    ORIENT_VERTICAL   = 1  /**< Extends downward:  (row + i, col) */
} Orientation;

/**
 * @struct ShipSpec
 * @brief Immutable template describing a ship class in the standard fleet.
 */
typedef struct ShipSpec {
    const char *name; /**< Human-readable class name */
    int length;       /**< Number of contiguous grid cells occupied */
} ShipSpec;

/**
 * @struct Ship
 * @brief Mutable runtime state for a single placed ship belonging to a player.
 *
 * Invariants:
 *  - 0 <= hits <= length
 *  - is_sunk == (hits >= length) once placed
 */
typedef struct Ship {
    char name[SHIP_NAME_MAX]; /**< Ship class name copied into fixed buffer */
    int length;               /**< Total cell span (2..5) */
    int row;                  /**< Starting row index (0..BOARD_SIZE-1), -1 if unplaced */
    int col;                  /**< Starting col index (0..BOARD_SIZE-1), -1 if unplaced */
    Orientation orientation;  /**< Placement axis */
    int hits;                 /**< Number of unique cells hit so far */
    bool is_sunk;             /**< True once hits == length */
} Ship;

/* --------------------------------------------------------------------------
 * Ship Lifecycle & Hit-Tracking API
 * -------------------------------------------------------------------------- */

/**
 * @brief Returns the specification (name and length) for fleet slot [0..FLEET_SIZE-1].
 * @param index Fleet slot index (0 to FLEET_SIZE - 1).
 * @return ShipSpec for the slot, or {NULL, 0} if index is out of range.
 */
ShipSpec ship_get_spec(int index);

/**
 * @brief Initializes a Ship struct before placement.
 * @param ship   Non-NULL pointer to the Ship to initialize.
 * @param name   Non-NULL NUL-terminated ship name.
 * @param length Positive length of the ship in grid cells.
 */
void ship_init(Ship *ship, const char *name, int length);

/**
 * @brief Records the placed coordinates and orientation on a Ship.
 * @param ship   Non-NULL pointer to the Ship.
 * @param row    Starting row index.
 * @param col    Starting column index.
 * @param orient Placement orientation (horizontal or vertical).
 */
void ship_place(Ship *ship, int row, int col, Orientation orient);

/**
 * @brief Records one hit against a Ship and updates its sunk status.
 * @param ship Non-NULL pointer to the targeted Ship.
 * @return true if this hit caused the ship to sink for the first time, false otherwise.
 */
bool ship_register_hit(Ship *ship);

#endif /* SHIP_H */
