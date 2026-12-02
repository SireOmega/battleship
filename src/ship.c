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
static const ShipSpec STANDARD_FLEET[FLEET_SIZE] = {
    { "Carrier",    5 },
    { "Battleship", 4 },
    { "Cruiser",    3 },
    { "Submarine",  3 },
    { "Destroyer",  2 }
};

ShipSpec ship_get_spec(int index) {
    if (index < 0 || index >= FLEET_SIZE) {
        ShipSpec invalid = { NULL, 0 };
        return invalid;
    }
    return STANDARD_FLEET[index];
}

void ship_init(Ship *ship, const char *name, int length) {
    if (ship == NULL || name == NULL) {
        return;
    }
    /* snprintf guarantees NUL-termination within SHIP_NAME_MAX bytes. */
    snprintf(ship->name, sizeof(ship->name), "%s", name);
    ship->length = length;
    ship->row = -1;
    ship->col = -1;
    ship->orientation = ORIENT_HORIZONTAL;
    ship->hits = 0;
    ship->is_sunk = false;
}

void ship_place(Ship *ship, int row, int col, Orientation orient) {
    if (ship == NULL) {
        return;
    }
    ship->row = row;
    ship->col = col;
    ship->orientation = orient;
}

bool ship_register_hit(Ship *ship) {
    if (ship == NULL || ship->is_sunk) {
        return false;
    }
    ship->hits++;
    if (ship->hits >= ship->length) {
        ship->is_sunk = true;
        return true; /* Transitioned from afloat to sunk on this hit */
    }
    return false;
}
