#include "logger.h"
#include "util.h"
#include <cstdio>

// ---------------------------------------------------------
// SAVE the whole game to a text file (all numbers, one line each)
// ---------------------------------------------------------
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    FILE* file = fopen(filename, "w");
    if (file == nullptr)
        return false;

    fprintf(file, "%d %d %d %d %d %d\n", playerFloor, playerRoom,
            energy, time, score, emergencyTripsLeft);

    fprintf(file, "%d\n", inventoryCount);
    for (int i = 0; i < inventoryCount; i++)
        fprintf(file, "%d ", (int)inventory[i]);
    fprintf(file, "\n");

    for (int i = 0; i < NUM_OBJECTIVES; i++)
        fprintf(file, "%d ", objectives[i] ? 1 : 0);
    fprintf(file, "\n");

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            fprintf(file, "%d", entityCounts[f][r]);
            for (int e = 0; e < entityCounts[f][r]; e++)
                fprintf(file, " %d", (int)roomEntities[f][r][e]);
            fprintf(file, "\n");
        }
    }

    fclose(file);
    return true;
}

// ---------------------------------------------------------
// LOAD a game saved by the function above
// ---------------------------------------------------------
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    FILE* file = fopen(filename, "r");
    if (file == nullptr)
        return false;

    // Read into temporary variables first, so a broken file cannot damage the game
    int f1, r1, e1, t1, s1, trips1, invCount1;
    char inv1[MAX_INVENTORY_CAPACITY];
    bool obj1[NUM_OBJECTIVES];
    char ent1[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int cnt1[NUM_FLOORS][ROOMS_PER_FLOOR];

    if (fscanf(file, "%d %d %d %d %d %d", &f1, &r1, &e1, &t1, &s1, &trips1) != 6 ||
        fscanf(file, "%d", &invCount1) != 1 ||
        invCount1 < 0 || invCount1 > MAX_INVENTORY_CAPACITY ||
        f1 < 1 || f1 > NUM_FLOORS || r1 < 1 || r1 > ROOMS_PER_FLOOR)
    {
        fclose(file);
        return false;
    }

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inv1[i] = ENT_NONE;

    for (int i = 0; i < invCount1; i++)
    {
        int v;
        if (fscanf(file, "%d", &v) != 1) { fclose(file); return false; }
        inv1[i] = (char)v;
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int v;
        if (fscanf(file, "%d", &v) != 1) { fclose(file); return false; }
        obj1[i] = (v != 0);
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            int c;
            if (fscanf(file, "%d", &c) != 1 || c < 0 || c > MAX_ENTITIES_PER_ROOM)
            {
                fclose(file);
                return false;
            }
            cnt1[f][r] = c;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                ent1[f][r][e] = ENT_NONE;
            for (int e = 0; e < c; e++)
            {
                int v;
                if (fscanf(file, "%d", &v) != 1) { fclose(file); return false; }
                ent1[f][r][e] = (char)v;
            }
        }
    }

    fclose(file);

    // Everything was read correctly, so copy it into the real game
    playerFloor = f1;  playerRoom = r1;
    energy = e1;       time = t1;      score = s1;
    emergencyTripsLeft = trips1;
    inventoryCount = invCount1;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) inventory[i] = inv1[i];
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = obj1[i];
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = cnt1[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomEntities[f][r][e] = ent1[f][r][e];
        }

    return true;
}

// ---------------------------------------------------------
// WRITE the end-of-game report
// ---------------------------------------------------------
void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    FILE* file = fopen(filename, "w");
    if (file == nullptr)
        return;

    fprintf(file, "========== THE LAST TRAIN - GAME SUMMARY ==========\n");
    fprintf(file, "Result           : %s\n", victory ? "MISSION COMPLETED (WIN)" : "MISSION NOT COMPLETED");
    fprintf(file, "Final score      : %d\n", score);
    fprintf(file, "Energy remaining : %d\n", remainingEnergy);
    fprintf(file, "Time remaining   : %d\n", remainingTime);
    fprintf(file, "\nObjectives:\n");
    fprintf(file, "  Master Key collected : %s\n", objectives[OBJ_MASTER_KEY] ? "YES" : "NO");
    fprintf(file, "  Clues 4 / 2 / 7      : %s / %s / %s\n",
            objectives[OBJ_CLUE_4] ? "YES" : "NO",
            objectives[OBJ_CLUE_2] ? "YES" : "NO",
            objectives[OBJ_CLUE_7] ? "YES" : "NO");
    fprintf(file, "  Cabinet unlocked     : %s\n", objectives[OBJ_CABINET_UNLOCKED] ? "YES" : "NO");
    fprintf(file, "  Train Key obtained   : %s\n", objectives[OBJ_TRAIN_KEY] ? "YES" : "NO");
    fprintf(file, "  Fuse installed       : %s\n", objectives[OBJ_FUSE_INSTALLED] ? "YES" : "NO");
    fprintf(file, "  Lift Pass collected  : %s\n", objectives[OBJ_LIFT_PASS] ? "YES" : "NO");
    fprintf(file, "  Passenger rescued    : %s\n", objectives[OBJ_PASSENGER_RESCUED] ? "YES" : "NO");
    fprintf(file, "  Cat secured          : %s\n", objectives[OBJ_CAT_SECURED] ? "YES" : "NO");
    fprintf(file, "  Train prepared       : %s\n", objectives[OBJ_TRAIN_PREPARED] ? "YES" : "NO");
    fprintf(file, "===================================================\n");

    fclose(file);
}
