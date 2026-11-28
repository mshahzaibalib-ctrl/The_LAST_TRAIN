#include "level.h"
#include "util.h"

#include <iostream>
#include <cstdio>
#include <cstring>
#include <cstdlib>

// --------------------------------------------------
// 1. CHECK IF A SYMBOL IS A GAME ENTITY
// --------------------------------------------------
bool isEntitySymbol(char symbol)
{
    switch (symbol)
    {
        case ENT_MASTER_KEY:
        case ENT_ENERGY_PACK:
        case ENT_EMERGENCY_TOOLKIT:
        case ENT_CLUE_4:
        case ENT_FUSE:
        case ENT_CAT:
        case ENT_CONTROL_PANEL:
        case ENT_LIFT_PASS:
        case ENT_PASSENGER:
        case ENT_MEDICAL_KIT:
        case ENT_EMERGENCY_CARD:
        case ENT_CLUE_2:
        case ENT_CLUE_7:
        case ENT_CABINET_TRAIN_KEY:
        case ENT_CAT_CARRIER:
        case ENT_OBSERVATION_TOKEN:

            return true;  // This symbol is an entity

        default:
            return false; // This symbol is not an entity
    }
}


// --------------------------------------------------
// 2. ADD AN ENTITY TO A ROOM
// --------------------------------------------------
void addRoomEntity(
    int floor,
    int room,
    char symbol,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // Check if floor is valid
    if (floor < 0 || floor >= NUM_FLOORS)
        return;

    // Check if room is valid
    if (room < 0 || room >= ROOMS_PER_FLOOR)
        return;

    // Check if room has space for another entity
    if (entityCounts[floor][room] >= MAX_ENTITIES_PER_ROOM)
        return;

    // Store the entity in the next empty position
    roomEntities[floor][room][entityCounts[floor][room]] = symbol;

    // Increase the entity count
    entityCounts[floor][room]++;
}


// --------------------------------------------------
// 3. LOAD THE BUILDING MAP
// --------------------------------------------------
bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // STEP A: Clear the arrays first

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        // Set all connections to empty
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            horizontalConn[f][r] = CONN_NONE;
        }

        // Clear all rooms
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
            {
                roomEntities[f][r][e] = ENT_NONE;
            }
        }
    }


    // STEP B: Read each floor

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        FILE* file = fopen(filename, "r");

        // If file cannot be opened, stop
        if (file == nullptr)
            return false;

        char line[MAX_LINE_LEN];
        char entityLine[MAX_LINE_LEN];

        int floorNumber = f + 1;
        bool found = false;

        // STEP C: Find the correct floor

        while (fgets(line, sizeof(line), file))
        {
            char label[20];

            sprintf(label, "F%d-R1", floorNumber);

            if (strstr(line, label) != nullptr)
            {
                found = true;
                break;
            }
        }

        // If floor was not found
        if (!found)
        {
            fclose(file);
            return false;
        }


        // STEP D: Read the line containing entities

        if (!fgets(entityLine, sizeof(entityLine), file))
        {
            fclose(file);
            return false;
        }


        // STEP E: Find connections between rooms

        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++)
        {
            char label1[20];
            char label2[20];

            sprintf(label1, "F%d-R%d", floorNumber, r + 1);
            sprintf(label2, "F%d-R%d", floorNumber, r + 2);

            char* pos1 = strstr(line, label1);
            char* pos2 = strstr(line, label2);

            // Skip if labels are not found
            if (pos1 == nullptr || pos2 == nullptr)
                continue;

            // Start searching after the first room label
            char* p = pos1 + strlen(label1);

            while (p < pos2)
            {
                // Normal door, window or blocked connection
                if (*p == 'D' || *p == 'W' || *p == '#')
                {
                    horizontalConn[f][r] = *p;
                    break;
                }

                // Check for a locked door
                if (*p == 'L')
                {
                    // L1 and L2 are lifts, not locked doors
                    if (!(p + 1 < pos2 && (p[1] == '1' || p[1] == '2')))
                    {
                        horizontalConn[f][r] = CONN_LOCKED_DOOR;
                        break;
                    }
                }

                p++;
            }
        }


        // STEP F: Find the column where each room label starts
        // (the label line and the entity line below it are aligned)

        int labelCol[ROOMS_PER_FLOOR];

        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            char label[20];
            sprintf(label, "F%d-R%d", floorNumber, r + 1);

            char* pos = strstr(line, label);

            if (pos == nullptr)
            {
                fclose(file);
                return false;
            }

            labelCol[r] = (int)(pos - line);
        }

        // Right wall of Room 4 = first '|' after the Room 4 label
        int rightWall = labelCol[ROOMS_PER_FLOOR - 1] + 12;

        for (int i = labelCol[ROOMS_PER_FLOOR - 1]; line[i] != '\0'; i++)
        {
            if (line[i] == '|')
            {
                rightWall = i;
                break;
            }
        }


        // STEP G: Put each entity into the room whose columns it sits in
        // Room k covers the columns from (its label - 2) up to the next room's (label - 2)

        for (int i = 0; entityLine[i] != '\0'; i++)
        {
            char symbol = entityLine[i];

            if (!isEntitySymbol(symbol))
                continue;

            int room = -1;

            for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            {
                int leftEdge = labelCol[r] - 2;
                int rightEdge = (r + 1 < ROOMS_PER_FLOOR) ? labelCol[r + 1] - 2 : rightWall;

                if (i > leftEdge && i < rightEdge)
                {
                    room = r;
                    break;
                }
            }

            if (room != -1)
            {
                addRoomEntity(f, room, symbol, roomEntities, entityCounts);
            }
        }

        // Close the file after reading this floor
        fclose(file);
    }

    // All floors were read successfully
    return true;
}


// --------------------------------------------------
// 4. LOAD THE INITIAL GAME SETTINGS
// --------------------------------------------------
bool loadInitialState(
    const char* filename,
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft)
{
    FILE* file = fopen(filename, "r");

    // Check if the file opened successfully
    if (file == nullptr)
        return false;


    // STEP A: Set default values

    playerFloor = 1;
    playerRoom = 1;

    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;

    inventoryCount = 0;
    emergencyTripsLeft = 0;


    // Empty the inventory
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        inventory[i] = ENT_NONE;
    }

    // Set all objectives to false
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }


    // STEP B: Read the initial state file

    char line[MAX_LINE_LEN];
    bool playerSelects = false;

    while (fgets(line, sizeof(line), file))
    {
        // Check if player selects the starting room
        if (strstr(line, "START_ROOM: PLAYER_SELECTS") != nullptr)
        {
            playerSelects = true;
        }

        // Read initial energy
        if (strstr(line, "INITIAL_ENERGY:") != nullptr)
        {
            energy = atoi(strchr(line, ':') + 1);
        }

        // Read initial time
        if (strstr(line, "INITIAL_TIME:") != nullptr)
        {
            time = atoi(strchr(line, ':') + 1);
        }

        // Read initial score
        if (strstr(line, "INITIAL_SCORE:") != nullptr)
        {
            score = atoi(strchr(line, ':') + 1);
        }
    }

    fclose(file);


    // STEP C: Ask the player to select a room

    if (playerSelects)
    {
        std::cout << "\n========== SELECT STARTING ROOM ==========\n";

        bool valid = false;

        while (!valid)
        {
            std::cout << "Enter floor number (1-" << NUM_FLOORS << "): ";
            if (!(std::cin >> playerFloor))
            {
                if (std::cin.eof()) return false;
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                playerFloor = 0;
            }

            std::cout << "Enter room number (1-" << ROOMS_PER_FLOOR << "): ";
            if (!(std::cin >> playerRoom))
            {
                if (std::cin.eof()) return false;
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                playerRoom = 0;
            }

            valid = validateStartingRoom(playerFloor, playerRoom, nullptr);

            if (!valid)
            {
                std::cout << "Invalid room. Please try again.\n";
            }
        }
    }

    return true;
}


// --------------------------------------------------
// 5. VALIDATE THE STARTING ROOM
// --------------------------------------------------
bool validateStartingRoom(
    int startFloor,
    int startRoom,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    // This parameter is not currently being used
    (void)horizontalConn;

    // Check floor number
    if (startFloor < 1 || startFloor > NUM_FLOORS)
        return false;

    // Check room number
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
        return false;

    return true;
}


// --------------------------------------------------
// 6. CONVERT ENTITY SYMBOL TO ITS NAME
// --------------------------------------------------
const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
        case ENT_MASTER_KEY:          return "Master Key";
        case ENT_ENERGY_PACK:         return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT:   return "Emergency Toolkit";
        case ENT_CLUE_4:              return "Clue Digit 4";
        case ENT_FUSE:                return "Fuse";
        case ENT_CAT:                 return "Stranded Cat";
        case ENT_CONTROL_PANEL:       return "Control Panel";
        case ENT_LIFT_PASS:           return "Lift Pass";
        case ENT_PASSENGER:           return "Passenger";
        case ENT_MEDICAL_KIT:         return "Medical Kit";
        case ENT_EMERGENCY_CARD:      return "Emergency Access Card";
        case ENT_CLUE_2:              return "Clue Digit 2";
        case ENT_CLUE_7:              return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY:   return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:         return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN:   return "Observation Token";

        default:
            return "Unknown Entity";
    }
}
