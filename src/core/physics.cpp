

// Movement validation and resource adjustments without structures

#include "physics.h"
#include "util.h"
#include <cstdlib>
// Check whether two rooms are directly connected
bool isDirectlyConnected(
    int fromF, int fromR,
    int toF, int toR,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char& outConnType)
{
    outConnType = CONN_NONE;

    // Check valid room numbers
    if (fromF < 1 || fromF > NUM_FLOORS ||
        toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR ||
        toR < 1 || toR > ROOMS_PER_FLOOR)
    {
        return false;
    }

    // Horizontal movement: same floor, next or previous room
    if (fromF == toF && abs(fromR - toR) == 1)
    {
        int roomIndex = (fromR < toR) ? fromR - 1 : toR - 1;

        outConnType = horizontalConn[fromF - 1][roomIndex];

        if (outConnType == CONN_NONE ||
            outConnType == CONN_SOLID_WALL)
            return false;

        return true;
    }

    // Vertical movement: adjacent floors, same room
    if (fromR == toR && abs(fromF - toF) == 1)
    {
        // Staircases connect Room 1 on Floors 1-3 and 4-5
        if (fromR == 1 &&
            ((fromF == 1 && toF == 2) ||
             (fromF == 2 && toF == 1) ||
             (fromF == 2 && toF == 3) ||
             (fromF == 3 && toF == 2) ||
             (fromF == 4 && toF == 5) ||
             (fromF == 5 && toF == 4)))
        {
            outConnType = 'S';
            return true;
        }

        // Lift 1 connects Floors 1 and 2
        if (fromR == 3 &&
            ((fromF == 1 && toF == 2) ||
             (fromF == 2 && toF == 1)))
        {
            outConnType = '1';
            return true;
        }
    }

    // Lift 2 connects Floors 2, 4 and 5
    if (fromR == toR &&
        ((fromF == 2 && toF == 4) ||
         (fromF == 4 && toF == 2) ||
         (fromF == 4 && toF == 5) ||
         (fromF == 5 && toF == 4) ||
         (fromF == 2 && toF == 5) ||
         (fromF == 5 && toF == 2)))
    {
        outConnType = '2';
        return true;
    }

    return false;
}


// Check whether the player can pass through a connection
bool canTraverse(
    int targetFloor,
    int targetRoom,
    char connType,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    int emergencyTripsLeft,
    bool lift2Operational)
{
    (void)targetFloor;
    (void)targetRoom;

    // A solid wall cannot be crossed
    if (connType == CONN_SOLID_WALL ||
        connType == CONN_NONE)
        return false;

    // Ordinary doors and windows can be crossed
    if (connType == CONN_DOOR ||
        connType == CONN_WINDOW)
        return true;

    // Locked door requires the Master Key
    if (connType == CONN_LOCKED_DOOR)
    {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }

    // Staircase
    if (connType == 'S')
        return true;

    // Lift 1
    if (connType == '1')
        return true;

    // Lift 2 requires it to be operational
    if (connType == '2')
    {
        return lift2Operational || emergencyTripsLeft > 0;
    }

    return false;
}


// Update energy and time
void applyResourceDelta(
    int& energy,
    int& time,
    int deltaEnergy,
    int deltaTime)
{
    energy += deltaEnergy;
    time += deltaTime;

    // Do not exceed maximum limits
    if (energy > MAX_ENERGY)
        energy = MAX_ENERGY;

    if (time > MAX_TIME)
        time = MAX_TIME;

    // Do not allow negative resources
    if (energy < 0)
        energy = 0;

    if (time < 0)
        time = 0;
}


// Update player score
void applyScoreDelta(int& score, int deltaScore)
{
    score += deltaScore;

    if (score < 0)
        score = 0;
}


// Check whether an item exists in inventory
bool hasItem(
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
            return true;
    }

    return false;
}


// Add an item to inventory
bool addItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    char itemSymbol)
{
    // Check inventory capacity
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        return false;

    // Do not add duplicate items
    if (hasItem(inventory, inventoryCount, itemSymbol))
        return false;

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;

    return true;
}


// Remove an item from inventory
bool removeItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            // Shift remaining items to fill the empty position
            for (int j = i; j < inventoryCount - 1; j++)
            {
                inventory[j] = inventory[j + 1];
            }

            inventoryCount--;
            inventory[inventoryCount] = ENT_NONE;

            return true;
        }
    }

    return false;
}
