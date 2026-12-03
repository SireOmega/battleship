/**
 * @file ship.c
 * @brief Author 1 — Ship metadata table and Ship lifecycle implementation.
 */

#include "ship.h"
#include <stdio.h>

/**
 * Standard 5-ship Battleship fleet definition.
 * Static internal linkage keeps this lookup table private to ship.c.
 */
/*
 * Lookup table mapping each fleet slot [0..FLEET_SIZE-1] to its ship class
 * name and cell length. Order defines placement sequence for both players.
 */
static const ShipSpec STANDARD_FLEET[FLEET_SIZE] = {
    { "Carrier",    5 },
    { "Battleship", 4 },
    { "Cruiser",    3 },
    { "Submarine",  3 },
    { "Destroyer",  2 }
};

/*
 * Retrieves the immutable ShipSpec template for a given fleet slot index.
 * Returns a zeroed/NULL sentinel spec when index is out of bounds.
 */
ShipSpec ship_get_spec(int index) {
    /* Guard against negative or out-of-range fleet slot indices. */
    if (index < 0 || index >= FLEET_SIZE) {
        ShipSpec invalid = { NULL, 0 };
        return invalid;
    }

    /* Return a copy of the matching fleet entry by value. */
    return STANDARD_FLEET[index];
}

/*
 * Initializes a Ship struct to a clean, unplaced, undamaged state.
 */
void ship_init(Ship *ship, const char *name, int length) {
    /* Validate required pointers before dereferencing. */
    if (ship == NULL || name == NULL) {
        return;
    }

    /* Copy the ship name safely; snprintf guarantees NUL-termination within SHIP_NAME_MAX bytes. */
    snprintf(ship->name, sizeof(ship->name), "%s", name);

    /* Set ship length and reset placement/damage fields to pre-placement defaults. */
    ship->length = length;
    ship->row = -1;
    ship->col = -1;
    ship->orientation = ORIENT_HORIZONTAL;
    ship->hits = 0;
    ship->is_sunk = false;
}

/*
 * Records the anchor coordinate (top-leftmost cell) and orientation on a Ship
 * once its placement on the board has been validated.
 */
void ship_place(Ship *ship, int row, int col, Orientation orient) {
    /* Ignore NULL pointers safely. */
    if (ship == NULL) {
        return;
    }

    /* Persist the starting grid coordinates and axis of extension. */
    ship->row = row;
    ship->col = col;
    ship->orientation = orient;
}

/*
 * Applies a single hit to a Ship and checks whether that hit sinks it.
 * Returns true only on the exact hit that transitions the ship to sunk.
 */
bool ship_register_hit(Ship *ship) {
    /* Ignore invalid pointers or hits against an already-sunk ship. */
    if (ship == NULL || ship->is_sunk) {
        return false;
    }

    /* Increment cumulative damage count. */
    ship->hits++;

    /* Mark the ship sunk once every segment has been hit. */
    if (ship->hits >= ship->length) {
        ship->is_sunk = true;
        return true; /* Transitioned from afloat to sunk on this hit */
    }

    /* Ship remains afloat after taking damage. */
    return false;
}
