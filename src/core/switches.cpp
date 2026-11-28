
#include "switches.h"
#include "physics.h"
#include <cstring>

// Check whether Lift 1 can be used
// Lift 1 connects Floors 1 and 2
bool canUseLift1(int fromFloor, int toFloor)
{
    if ((fromFloor == 1 && toFloor == 2) ||
        (fromFloor == 2 && toFloor == 1))
    {
        return true;
    }

    return false;
}


// Check whether Lift 2 can be used
// Lift 2 connects Floors 2, 4 and 5
bool canUseLift2(int fromFloor, int toFloor,
                 bool lift2Operational,
                 int emergencyTripsLeft)
{
    bool validFloors =
        (fromFloor == 2 && (toFloor == 4 || toFloor == 5)) ||
        (fromFloor == 4 && (toFloor == 2 || toFloor == 5)) ||
        (fromFloor == 5 && (toFloor == 2 || toFloor == 4));

    if (!validFloors)
        return false;

    // Normal operation
    if (lift2Operational)
        return true;

    // Emergency trips can be used if the lift is not operational
    if (emergencyTripsLeft > 0)
        return true;

    return false;
}


// Check whether the Floor 3 locked door can be unlocked
// Master Key is required
bool unlockFloor3Door(
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount)
{
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}


// Install the fuse in the control panel
bool installFuseControlPanel(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& score)
{
    // Check whether fuse is already installed
    if (objectives[OBJ_FUSE_INSTALLED])
        return false;

    // Check whether player has collected the fuse
    if (!hasItem(inventory, inventoryCount, ENT_FUSE))
        return false;

    // Remove fuse from inventory
    if (!removeItem(inventory, inventoryCount, ENT_FUSE))
        return false;

    // Update objectives
    objectives[OBJ_FUSE_COLLECTED] = true;
    objectives[OBJ_FUSE_INSTALLED] = true;

    // Add score
    applyScoreDelta(score, SCORE_INSTALL_FUSE);

    return true;
}


// Verify the cabinet code
// The three clue digits are 4, 2 and 7
bool verifyCabinetCode(
    const char* enteredCode,
    const bool objectives[NUM_OBJECTIVES])
{
    // All three clues must have been collected
    if (!objectives[OBJ_CLUE_4] ||
        !objectives[OBJ_CLUE_2] ||
        !objectives[OBJ_CLUE_7])
    {
        return false;
    }

    // Check entered code
    if (enteredCode == nullptr)
        return false;

    return strcmp(enteredCode, "427") == 0;
}
