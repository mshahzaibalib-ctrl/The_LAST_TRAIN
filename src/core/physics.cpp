#include "simulator.h"
#include "physics.h"
#include "level.h"
#include "config.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"

#include <iostream>
#include <cstring>

using namespace std;

// Helper function: clear bad input and skip to the end of the line
static void clearBadInputLine()
{
    cin.clear();
    char ch = '\0';
    while (cin.get(ch))
    {
        if (ch == '\n')
        {
            break;
        }
    }
}

// Helper function: convert a string to lowercase in place
static void toLowerCase(char* str)
{
    for (int i = 0; str[i] != '\0'; i++)
    {
        if (str[i] >= 'A' && str[i] <= 'Z')
        {
            str[i] = (char)(str[i] + ('a' - 'A'));
        }
    }
}

// =====================================================
// FUNCTION 1: CHECK END CONDITIONS
// =====================================================
bool checkEndConditions(int energy, int time,
                        const bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_MISSION_WON])
    {
        cout << "\n====================================\n";
        cout << "       MISSION COMPLETED!\n";
        cout << "       THE LAST TRAIN\n";
        cout << "====================================\n";
        return true;
    }

    if (objectives[OBJ_MISSION_FAILED])
    {
        cout << "\nMISSION FAILED!\n";
        return true;
    }

    if (energy <= 0)
    {
        cout << "\nGAME OVER! You ran out of energy.\n";
        return true;
    }

    if (time <= 0)
    {
        cout << "\nGAME OVER! Time has expired.\n";
        return true;
    }

    return false;
}

// =====================================================
// FUNCTION 2: HANDLE ROOM INSPECTION
// =====================================================
bool handleInspectCommand(
    int currentFloor,
    int currentRoom,
    int& energy,
    int& time,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCount,
    bool objectives[NUM_OBJECTIVES],
    int& score)
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
    {
        cout << "Invalid room location!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
    {
        cout << "Not enough resources!\n";
        return false;
    }

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    if (entityCount < 0)
    {
        return false;
    }

    if (entityCount > MAX_ENTITIES_PER_ROOM)
    {
        entityCount = MAX_ENTITIES_PER_ROOM;
    }

    cout << "\n========== ROOM INSPECTION ==========\n";
    cout << "Floor: " << currentFloor << " | Room: " << currentRoom << "\n";

    if (entityCount == 0)
    {
        cout << "This room is empty.\n";
    }
    else
    {
        for (int i = 0; i < entityCount; i++)
        {
            char symbol = roomEntities[f][r][i];
            cout << "- " << getEntityName(symbol) << " (" << symbol << ")\n";

            if (symbol == ENT_CLUE_4 && !objectives[OBJ_CLUE_4])
            {
                objectives[OBJ_CLUE_4] = true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
                cout << "Clue 4 discovered! +10 points\n";
            }
            else if (symbol == ENT_CLUE_2 && !objectives[OBJ_CLUE_2])
            {
                objectives[OBJ_CLUE_2] = true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
                cout << "Clue 2 discovered! +10 points\n";
            }
            else if (symbol == ENT_CLUE_7 && !objectives[OBJ_CLUE_7])
            {
                objectives[OBJ_CLUE_7] = true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
                cout << "Clue 7 discovered! +10 points\n";
            }
        }
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    cout << "\nEnergy: " << energy
         << " | Time: " << time
         << " | Score: " << score << "\n";

    return true;
}

// =====================================================
// FUNCTION 3: HANDLE ITEM COLLECTION
// =====================================================
bool handleCollectCommand(
    char itemSymbol,
    int currentFloor,
    int currentRoom,
    int& energy,
    int& time,
    int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
    {
        cout << "Invalid location!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
    {
        return false;
    }

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    if (entityCount < 0)
    {
        return false;
    }

    if (entityCount > MAX_ENTITIES_PER_ROOM)
    {
        entityCount = MAX_ENTITIES_PER_ROOM;
    }

    int itemIndex = -1;
    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == itemSymbol)
        {
            itemIndex = i;
            break;
        }
    }

    if (itemIndex == -1)
    {
        cout << "Item not found in this room!\n";
        return false;
    }

    if (itemSymbol == ENT_CLUE_4 ||
        itemSymbol == ENT_CLUE_2 ||
        itemSymbol == ENT_CLUE_7)
    {
        cout << "Inspect the room to discover this clue.\n";
        return false;
    }

    if (itemSymbol == ENT_PASSENGER ||
        itemSymbol == ENT_CAT ||
        itemSymbol == ENT_CONTROL_PANEL ||
        itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        cout << getEntityName(itemSymbol)
             << " cannot be picked up. Use the right item or command instead.\n";
        return false;
    }

    bool automaticItem =
        (itemSymbol == ENT_ENERGY_PACK ||
         itemSymbol == ENT_EMERGENCY_TOOLKIT ||
         itemSymbol == ENT_OBSERVATION_TOKEN ||
         itemSymbol == ENT_EMERGENCY_CARD);

    if (!automaticItem && inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        cout << "Inventory is full!\n";
        return false;
    }

    if (!automaticItem)
    {
        if (!addItem(inventory, inventoryCount, itemSymbol))
        {
            cout << "Unable to add item!\n";
            return false;
        }
    }

    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    if (itemSymbol == ENT_ENERGY_PACK)
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "Energy Pack collected: +25 Energy\n";
    }
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Emergency Toolkit collected: +15 Energy\n";
    }
    else if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "Observation Token collected: +15 Time\n";
    }
    else if (itemSymbol == ENT_EMERGENCY_CARD)
    {
        cout << "Emergency Access Card collected!\n";
    }
    else
    {
        cout << getEntityName(itemSymbol) << " collected!\n";
    }

    if (itemSymbol == ENT_MASTER_KEY && !objectives[OBJ_MASTER_KEY])
    {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }
    else if (itemSymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    else if (itemSymbol == ENT_LIFT_PASS && !objectives[OBJ_LIFT_PASS])
    {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
    }

    for (int i = itemIndex; i < entityCount - 1; i++)
    {
        roomEntities[f][r][i] = roomEntities[f][r][i + 1];
    }
    entityCount--;

    cout << "Energy: " << energy
         << " | Time: " << time
         << " | Score: " << score << "\n";

    return true;
}

// =====================================================
// FUNCTION 4: HANDLE ITEM USE
// =====================================================
bool handleUseCommand(
    char itemSymbol,
    int currentFloor,
    int currentRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS ||
        currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
    {
        cout << "Invalid location!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
    {
        return false;
    }

    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "You do not have this item!\n";
        return false;
    }

    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1)
        {
            cout << "Go to F4-R1 to rescue the passenger.\n";
            return false;
        }

        if (objectives[OBJ_PASSENGER_RESCUED])
        {
            cout << "Passenger already rescued!\n";
            return false;
        }

        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        removeItem(inventory, inventoryCount, itemSymbol);
        cout << "Passenger rescued! +100 points\n";
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3)
        {
            cout << "Go to F3-R3 to secure the cat.\n";
            return false;
        }

        if (objectives[OBJ_CAT_SECURED])
        {
            cout << "Cat already secured!\n";
            return false;
        }

        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        removeItem(inventory, inventoryCount, itemSymbol);
        cout << "Cat secured! +100 points\n";
    }
    else if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            cout << "Go to F3-R4 to install the fuse.\n";
            return false;
        }

        if (objectives[OBJ_FUSE_INSTALLED])
        {
            cout << "Fuse is already installed!\n";
            return false;
        }

        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))
        {
            cout << "Fuse installation failed!\n";
            return false;
        }

        cout << "Fuse installed successfully!\n";

        if (objectives[OBJ_LIFT_PASS])
        {
            objectives[OBJ_LIFT2_ACTIVE] = true;
            cout << "Lift 2 is now operational!\n";
        }
        else
        {
            cout << "Collect the Lift Pass to use Lift 2 normally.\n";
        }
    }
    else
    {
        cout << "This item cannot be used here.\n";
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

    cout << "Energy: " << energy
         << " | Time: " << time
         << " | Score: " << score << "\n";

    return true;
}

// =====================================================
// FUNCTION 5: HANDLE CABINET UNLOCK
// =====================================================
bool handleUnlockCabinetCommand(
    const char* code,
    int currentFloor,
    int currentRoom,
    bool objectives[NUM_OBJECTIVES],
    int& score,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int& entityCount)
{
    if (currentFloor != 5 || currentRoom != 1)
    {
        cout << "The cabinet is located at F5-R1.\n";
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "Cabinet is already unlocked!\n";
        return false;
    }

    if (!verifyCabinetCode(code, objectives))
    {
        cout << "Incorrect code or clues not discovered!\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;

    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    applyScoreDelta(score, SCORE_TRAIN_KEY);

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == ENT_CABINET_TRAIN_KEY)
        {
            for (int j = i; j < entityCount - 1; j++)
            {
                roomEntities[f][r][j] = roomEntities[f][r][j + 1];
            }
            entityCount--;
            break;
        }
    }

    cout << "Cabinet unlocked!\n";
    cout << "Train Key obtained! +40 points\n";

    return true;
}

// =====================================================
// FUNCTION 6: HANDLE MOVEMENT
// =====================================================
bool handleMoveCommand(
    int targetFloor,
    int targetRoom,
    int& currentFloor,
    int& currentRoom,
    int& energy,
    int& time,
    const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    int& emergencyTripsLeft,
    bool lift2Operational)
{
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
    {
        cout << "Invalid destination!\n";
        return false;
    }

    if (targetFloor == currentFloor && targetRoom == currentRoom)
    {
        cout << "You are already in this room!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
    {
        return false;
    }

    char connectionType = CONN_NONE;

    if (!isDirectlyConnected(currentFloor, currentRoom,
                             targetFloor, targetRoom,
                             horizontalConn, connectionType))
    {
        cout << "There is no direct connection to that room!\n";
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, connectionType,
                     inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational))
    {
        cout << "You cannot use this connection!\n";
        return false;
    }

    int energyCost = COST_MOVE_ORDINARY_ENERGY;
    int timeCost = COST_MOVE_ORDINARY_TIME;

    if (connectionType == CONN_WINDOW)
    {
        energyCost = COST_MOVE_WINDOW_ENERGY;
        timeCost = COST_MOVE_WINDOW_TIME;
    }
    else if (connectionType == '1' || connectionType == '2')
    {
        energyCost = COST_MOVE_LIFT_ENERGY;
        timeCost = COST_MOVE_LIFT_TIME;
    }

    bool emergencyLiftUse = (connectionType == '2' && !lift2Operational);

    if (emergencyLiftUse && emergencyTripsLeft <= 0)
    {
        cout << "No emergency lift trips remaining!\n";
        return false;
    }

    applyResourceDelta(energy, time, energyCost, timeCost);

    if (emergencyLiftUse)
    {
        emergencyTripsLeft--;
        cout << "Emergency Lift 2 trip used. Trips left: "
             << emergencyTripsLeft << "\n";
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    cout << "Movement successful!\n";
    cout << "New location: F" << currentFloor << "-R" << currentRoom << "\n";
    cout << "Energy: " << energy << " | Time: " << time << "\n";

    return true;
}

// =====================================================
// FUNCTION 7: MAIN SIMULATION LOOP
// =====================================================
void runSimulation(
    int& playerFloor,
    int& playerRoom,
    int& energy,
    int& time,
    int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    cout << "\n========================================\n";
    cout << "          THE LAST TRAIN\n";
    cout << "========================================\n";
    cout << "Type HELP to see available commands.\n";

    char command[64];

    while (true)
    {
        if (checkEndConditions(energy, time, objectives))
        {
            break;
        }

        cout << "\n----------------------------------------\n";
        cout << "Location: F" << playerFloor << "-R" << playerRoom << "\n";
        cout << "Energy: " << energy
             << " | Time: " << time
             << " | Score: " << score << "\n";
        cout << "\nEnter command: ";

        if (!(cin >> command))
        {
            if (cin.eof())
            {
                cout << "\nInput ended. Exiting the game.\n";
                break;
            }
            clearBadInputLine();
            cout << "Invalid input. Try again.\n";
            continue;
        }

        toLowerCase(command);

        if (strcmp(command, "help") == 0)
        {
            cout << "\nAVAILABLE COMMANDS\n";
            cout << "HELP                 - Show commands\n";
            cout << "STATUS               - Show game status\n";
            cout << "INSPECT              - Inspect current room\n";
            cout << "MOVE floor room      - Move to another room\n";
            cout << "COLLECT symbol       - Collect an item\n";
            cout << "USE symbol           - Use an inventory item\n";
            cout << "UNLOCK code          - Unlock the cabinet\n";
            cout << "PREPARE              - Prepare the train (F5-R2)\n";
            cout << "MAP                  - Show the building map\n";
            cout << "GOALS                - Show the objectives checklist\n";
            cout << "SAVE                 - Save the game to out/savegame.txt\n";
            cout << "LOAD                 - Load the game from out/savegame.txt\n";
            cout << "QUIT                 - Exit the game\n";
        }
        else if (strcmp(command, "status") == 0)
        {
            cout << "\n========== GAME STATUS ==========\n";
            cout << "Location: F" << playerFloor << "-R" << playerRoom << "\n";
            cout << "Energy: " << energy << "\n";
            cout << "Time: " << time << "\n";
            cout << "Score: " << score << "\n";
            cout << "\nInventory: ";

            if (inventoryCount == 0)
            {
                cout << "Empty";
            }
            else
            {
                for (int i = 0; i < inventoryCount; i++)
                {
                    cout << inventory[i] << " ";
                }
            }

            cout << "\nEmergency lift trips: " << emergencyTripsLeft << "\n";
            cout << "Passenger rescued: " << (objectives[OBJ_PASSENGER_RESCUED] ? "Yes" : "No") << "\n";
            cout << "Cat secured: " << (objectives[OBJ_CAT_SECURED] ? "Yes" : "No") << "\n";
            cout << "Lift 2 active: " << (objectives[OBJ_LIFT2_ACTIVE] ? "Yes" : "No") << "\n";
        }
        else if (strcmp(command, "inspect") == 0)
        {
            int f = playerFloor - 1;
            int r = playerRoom - 1;

            handleInspectCommand(
                playerFloor, playerRoom,
                energy, time,
                roomEntities,
                entityCounts[f][r],
                objectives, score
            );
        }
        else if (strcmp(command, "move") == 0)
        {
            int targetFloor = 0;
            int targetRoom = 0;

            if (!(cin >> targetFloor >> targetRoom))
            {
                cout << "Enter a valid floor and room number.\n";
                clearBadInputLine();
                continue;
            }

            bool lift2Operational =
                objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];

            handleMoveCommand(
                targetFloor, targetRoom,
                playerFloor, playerRoom,
                energy, time,
                horizontalConn,
                inventory, inventoryCount,
                emergencyTripsLeft,
                lift2Operational
            );
        }
        else if (strcmp(command, "collect") == 0)
        {
            char symbol = '\0';

            if (!(cin >> symbol))
            {
                cout << "Enter an item symbol.\n";
                clearBadInputLine();
                continue;
            }

            int f = playerFloor - 1;
            int r = playerRoom - 1;

            bool collected = handleCollectCommand(
                symbol,
                playerFloor, playerRoom,
                energy, time, score,
                roomEntities,
                entityCounts[f][r],
                inventory, inventoryCount,
                objectives
            );

            if (collected && symbol == ENT_EMERGENCY_CARD)
            {
                emergencyTripsLeft = 3;
                cout << "Three emergency lift trips granted!\n";
            }
        }
        else if (strcmp(command, "use") == 0)
        {
            char symbol = '\0';

            if (!(cin >> symbol))
            {
                cout << "Enter an item symbol.\n";
                clearBadInputLine();
                continue;
            }

            handleUseCommand(
                symbol,
                playerFloor, playerRoom,
                energy, time, score,
                inventory, inventoryCount,
                objectives
            );

            if (objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS])
            {
                objectives[OBJ_LIFT2_ACTIVE] = true;
            }
        }
        else if (strcmp(command, "unlock") == 0)
        {
            char code[64];
            if (!(cin >> code))
            {
                cout << "Enter a cabinet code.\n";
                clearBadInputLine();
                continue;
            }

            int f = playerFloor - 1;
            int r = playerRoom - 1;

            if (energy <= 0 || time <= 0)
            {
                cout << "Not enough resources!\n";
            }
            else
            {
                bool unlocked = handleUnlockCabinetCommand(
                    code,
                    playerFloor, playerRoom,
                    objectives, score,
                    roomEntities,
                    entityCounts[f][r]
                );

                if (unlocked)
                {
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }
        }
        else if (strcmp(command, "prepare") == 0)
        {
            if (playerFloor != 5 || playerRoom != 2)
            {
                cout << "Go to F5-R2 to prepare the train.\n";
            }
            else if (!objectives[OBJ_TRAIN_KEY])
            {
                cout << "You need the Train Key!\n";
            }
            else if (!objectives[OBJ_PASSENGER_RESCUED])
            {
                cout << "Rescue the passenger first!\n";
            }
            else if (!objectives[OBJ_CAT_SECURED])
            {
                cout << "Secure the cat first!\n";
            }
            else if (!objectives[OBJ_FUSE_INSTALLED] || !objectives[OBJ_LIFT_PASS])
            {
                cout << "Restore Lift 2 and collect its pass first!\n";
            }
            else if (energy <= 0 || time <= 0)
            {
                cout << "Not enough resources!\n";
            }
            else
            {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                objectives[OBJ_TRAIN_PREPARED] = true;
                applyScoreDelta(score, SCORE_PREPARE_TRAIN);
                cout << "Train prepared! +100 points\n";

                objectives[OBJ_MISSION_WON] = true;
                applyScoreDelta(score, SCORE_MISSION_VICTORY);
                cout << "Mission completed! +100 points\n";
            }
        }
        else if (strcmp(command, "map") == 0)
        {
            renderAsciiBuilding(playerFloor, playerRoom);
        }
        else if (strcmp(command, "goals") == 0 || strcmp(command, "objectives") == 0)
        {
            renderObjectivesChecklist(objectives);
        }
        else if (strcmp(command, "save") == 0)
        {
            if (saveGameStateToFile("out/savegame.txt",
                                    playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives,
                                    emergencyTripsLeft, roomEntities, entityCounts))
            {
                cout << "Game saved to out/savegame.txt\n";
            }
            else
            {
                cout << "Could not save the game (does the out/ folder exist?).\n";
            }
        }
        else if (strcmp(command, "load") == 0)
        {
            if (loadGameStateFromFile("out/savegame.txt",
                                      playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives,
                                      emergencyTripsLeft, roomEntities, entityCounts))
            {
                cout << "Game loaded. You are at F" << playerFloor << "-R" << playerRoom << "\n";
            }
            else
            {
                cout << "No valid save file found.\n";
            }
        }
        else if (strcmp(command, "quit") == 0)
        {
            cout << "\nYou have exited the simulation.\n";
            break;
        }
        else
        {
            cout << "Unknown command. Type HELP for instructions.\n";
        }
    }

    cout << "\n========== FINAL GAME STATUS ==========\n";
    cout << "Final Score: " << score << "\n";
    cout << "Energy: " << energy << "\n";
    cout << "Time: " << time << "\n";
    cout << "=======================================\n";

    writeGameSummaryReport("out/game_summary.txt", score, energy, time,
                           objectives, objectives[OBJ_MISSION_WON]);
    cout << "Summary written to out/game_summary.txt\n";
}
