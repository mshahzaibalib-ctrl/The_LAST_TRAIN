#include "physics.h"
#include "util.h"
#include <cstdlib>

using namespace std;

// Check whether two rooms are directly connected
bool isDirectlyConnected(
    int fromF, int fromR,
    int toF, int toR,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char& outConnType)
{
    outConnType = CONN_NONE;

    // Step 1: Check valid floor and room bounds
    if (fromF < 1 || fromF > NUM_FLOORS ||
        toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR ||
        toR < 1 || toR > ROOMS_PER_FLOOR)
    {
        return false;
    }

    // Step 2: Check horizontal connection on the same floor
    if (fromF == toF && abs(fromR - toR) == 1)
    {
        int roomIndex = (fromR < toR) ? (fromR - 1) : (toR - 1);
        outConnType = horizontalConn[fromF - 1][roomIndex];

        if (outConnType == CONN_NONE || outConnType == CONN_SOLID_WALL)
        {
            return false;
        }

        return true;
    }

    // Step 3: Check vertical connections between adjacent floors in the same room
    if (fromR == toR && abs(fromF - toF) == 1)
    {
        // Staircase in Room 1: F1-F2, F2-F3, F4-F5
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

        // Lift 1 in Room 3: F1-F2
        if (fromR == 3 &&
            ((fromF == 1 && toF == 2) ||
             (fromF == 2 && toF == 1)))
        {
            outConnType = '1';
            return true;
        }
    }

    // Step 4: Lift 2 connects F2, F4, and F5 in the same room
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

    if (connType == CONN_SOLID_WALL || connType == CONN_NONE)
    {
        return false;
    }

    if (connType == CONN_DOOR || connType == CONN_WINDOW)
    {
        return true;
    }

    if (connType == CONN_LOCKED_DOOR)
    {
        return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    }

    if (connType == 'S' || connType == '1')
    {
        return true;
    }

    if (connType == '2')
    {
        if (lift2Operational || emergencyTripsLeft > 0)
        {
            return true;
        }
        return false;
    }

    return false;
}

// Update energy and time while keeping them in valid bounds
void applyResourceDelta(
    int& energy,
    int& time,
    int deltaEnergy,
    int deltaTime)
{
    energy += deltaEnergy;
    time += deltaTime;

    if (energy > MAX_ENERGY) energy = MAX_ENERGY;
    if (time > MAX_TIME) time = MAX_TIME;

    if (energy < 0) energy = 0;
    if (time < 0) time = 0;
}

// Update score without going below zero
void applyScoreDelta(int& score, int deltaScore)
{
    score += deltaScore;
    if (score < 0)
    {
        score = 0;
    }
}

// Check whether an item symbol is in inventory
bool hasItem(
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            return true;
        }
    }
    return false;
}

// Add an item to inventory if not full and not a duplicate
bool addItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    char itemSymbol)
{
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        return false;
    }

    if (hasItem(inventory, inventoryCount, itemSymbol))
    {
        return false;
    }

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

// Remove an item from inventory and shift remaining items left
bool removeItem(
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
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
