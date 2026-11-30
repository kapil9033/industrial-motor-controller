/* 
* Six-step commutation mapping module 
*
* Copyright (c) [Year] [Author]
*
* Licensed under the [License] license.
*
*/

#include <stdint.h>
#include "motor_control.h"

// Enum for commutation sectors
typedef enum {
    SECTOR_0, SECTOR_1, SECTOR_2, SECTOR_3, SECTOR_4, SECTOR_5
} commutation_sector_t;

// Hall-state-to-sector mapping
const commutation_sector_t hall_to_sector[6] = {
    SECTOR_0, SECTOR_1, SECTOR_2, SECTOR_3, SECTOR_4, SECTOR_5
};

// Function to map Hall state to sector
static commutation_sector_t commutation_map(const uint8_t hall_state) {
    if (hall_state == 0 || hall_state == 7) {
        // Invalid Hall state
        return -1;
    } else {
        return hall_to_sector[hall_state - 1];
    }
}

// Lookup function for Hall-state-to-sector mapping
uint8_t commutation_lookup(const uint8_t hall_state) {
    commutation_sector_t sector = commutation_map(hall_state);
    if (sector == -1) {
        // Invalid Hall state
        return 0;
    } else if (sector == UNASSIGNED) {
        // Valid Hall state but unassigned sector
        return 1;
    } else {
        // Successfully mapped Hall state
        return 2;
    }
}