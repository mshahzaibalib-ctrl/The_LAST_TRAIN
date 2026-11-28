#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <cstdio>
#include <cstring>

// Short status line: where you are, resources, inventory
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    printHeader("GAME STATUS");
    std::cout << "Location: F" << playerFloor << "-R" << playerRoom << "\n";
    std::cout << "Energy: " << energy << " | Time: " << time << " | Score: " << score << "\n";
    std::cout << "Inventory: ";
    if (inventoryCount == 0)
        std::cout << "Empty";
    for (int i = 0; i < inventoryCount; i++)
        std::cout << inventory[i] << " (" << getEntityName(inventory[i]) << ")  ";
    std::cout << "\nEmergency lift trips: " << emergencyTripsLeft << "\n";
}

// List what is in one room
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    std::cout << "Room F" << floor << "-R" << room << " contains: ";
    if (entityCount == 0)
        std::cout << "nothing";
    for (int i = 0; i < entityCount; i++)
        std::cout << roomEntities[floor - 1][room - 1][i] << " ";
    std::cout << "\n";
}

// Small map of the 5 floors x 4 rooms. [XX] marks the player.
void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    printHeader("BUILDING MAP");
    for (int f = NUM_FLOORS; f >= 1; f--)
    {
        std::cout << "Floor " << f << "  ";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
        {
            if (f == playerFloor && r == playerRoom)
                std::cout << "[ YOU ]";
            else
                std::cout << "[F" << f << "-R" << r << "]";
            std::cout << " ";
        }
        std::cout << "\n";
    }
    std::cout << "\nStairs: R1 (F1-F2, F2-F3, F4-F5) | Lift 1: R3 (F1-F2) | Lift 2: F2, F4, F5\n";
}

// Tick list of all goals
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    printHeader("OBJECTIVES");
    std::cout << (objectives[OBJ_MASTER_KEY]        ? "[X] " : "[ ] ") << "Collect Master Key\n";
    std::cout << (objectives[OBJ_CLUE_4]            ? "[X] " : "[ ] ") << "Find Clue 4\n";
    std::cout << (objectives[OBJ_CLUE_2]            ? "[X] " : "[ ] ") << "Find Clue 2\n";
    std::cout << (objectives[OBJ_CLUE_7]            ? "[X] " : "[ ] ") << "Find Clue 7\n";
    std::cout << (objectives[OBJ_CABINET_UNLOCKED]  ? "[X] " : "[ ] ") << "Unlock Cabinet (get Train Key)\n";
    std::cout << (objectives[OBJ_FUSE_INSTALLED]    ? "[X] " : "[ ] ") << "Install Fuse in Control Panel\n";
    std::cout << (objectives[OBJ_LIFT_PASS]         ? "[X] " : "[ ] ") << "Collect Lift Pass\n";
    std::cout << (objectives[OBJ_PASSENGER_RESCUED] ? "[X] " : "[ ] ") << "Rescue Passenger\n";
    std::cout << (objectives[OBJ_CAT_SECURED]       ? "[X] " : "[ ] ") << "Secure Cat\n";
    std::cout << (objectives[OBJ_TRAIN_PREPARED]    ? "[X] " : "[ ] ") << "Prepare Train at F5-R2\n";
}

// Print the whole building architecture exactly as drawn in data/building.txt
void renderBuildingFile(const char* filename)
{
    FILE* file = fopen(filename, "r");
    if (file == nullptr)
    {
        std::cout << "(Could not open " << filename << " to show the building.)\n";
        return;
    }

    printHeader("BUILDING ARCHITECTURE");

    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), file))
    {
        // remove the end-of-line characters (also Windows \r)
        int len = (int)strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[len - 1] = '\0';
            len--;
        }
        std::cout << line << "\n";
    }

    fclose(file);
    std::cout << "\n";
}
