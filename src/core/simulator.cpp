
#include "simulator.h"
#include "physics.h"
#include "level.h"
#include "config.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"

#include <iostream>
#include <string>
#include <sstream>
#include <limits>

// =====================================================
// FUNCTION 1: CHECK END CONDITIONS
// =====================================================

bool checkEndConditions(int energy, int time,
                        const bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_MISSION_WON])
    {
        std::cout << "\n====================================\n";
        std::cout << "       MISSION COMPLETED!\n";
        std::cout << "       THE LAST TRAIN\n";
        std::cout << "====================================\n";
        return true;
    }

    if (objectives[OBJ_MISSION_FAILED])
    {
        std::cout << "\nMISSION FAILED!\n";
        return true;
    }

    if (energy <= 0)
    {
        std::cout << "\nGAME OVER! You ran out of energy.\n";
        return true;
    }

    if (time <= 0)
    {
        std::cout << "\nGAME OVER! Time has expired.\n";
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
        std::cout << "Invalid room location!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
    {
        std::cout << "Not enough resources!\n";
        return false;
    }

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    if (entityCount < 0)
        return false;

    if (entityCount > MAX_ENTITIES_PER_ROOM)
        entityCount = MAX_ENTITIES_PER_ROOM;

    std::cout << "\n========== ROOM INSPECTION ==========\n";
    std::cout << "Floor: " << currentFloor
              << " | Room: " << currentRoom << "\n";

    if (entityCount == 0)
    {
        std::cout << "This room is empty.\n";
    }
    else
    {
        for (int i = 0; i < entityCount; i++)
        {
            char symbol = roomEntities[f][r][i];

            std::cout << "- " << getEntityName(symbol)
                      << " (" << symbol << ")\n";

            if (symbol == ENT_CLUE_4 &&
                !objectives[OBJ_CLUE_4])
            {
                objectives[OBJ_CLUE_4] = true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
                std::cout << "Clue 4 discovered! +10 points\n";
            }
            else if (symbol == ENT_CLUE_2 &&
                     !objectives[OBJ_CLUE_2])
            {
                objectives[OBJ_CLUE_2] = true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
                std::cout << "Clue 2 discovered! +10 points\n";
            }
            else if (symbol == ENT_CLUE_7 &&
                     !objectives[OBJ_CLUE_7])
            {
                objectives[OBJ_CLUE_7] = true;
                applyScoreDelta(score, SCORE_CLUE_FOUND);
                std::cout << "Clue 7 discovered! +10 points\n";
            }
        }
    }

    applyResourceDelta(
        energy, time,
        COST_INSPECT_ENERGY,
        COST_INSPECT_TIME
    );

    std::cout << "\nEnergy: " << energy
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
        std::cout << "Invalid location!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
        return false;

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    if (entityCount < 0)
        return false;

    if (entityCount > MAX_ENTITIES_PER_ROOM)
        entityCount = MAX_ENTITIES_PER_ROOM;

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
        std::cout << "Item not found in this room!\n";
        return false;
    }

    // Clues are discovered through inspection
    if (itemSymbol == ENT_CLUE_4 ||
        itemSymbol == ENT_CLUE_2 ||
        itemSymbol == ENT_CLUE_7)
    {
        std::cout << "Inspect the room to discover this clue.\n";
        return false;
    }

    // People, the cat, the panel and the cabinet cannot be picked up
    if (itemSymbol == ENT_PASSENGER ||
        itemSymbol == ENT_CAT ||
        itemSymbol == ENT_CONTROL_PANEL ||
        itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        std::cout << getEntityName(itemSymbol) << " cannot be picked up. Use the right item or command instead.\n";
        return false;
    }

    // These items are applied immediately
    bool automaticItem =
        itemSymbol == ENT_ENERGY_PACK ||
        itemSymbol == ENT_EMERGENCY_TOOLKIT ||
        itemSymbol == ENT_OBSERVATION_TOKEN ||
        itemSymbol == ENT_EMERGENCY_CARD;

    if (!automaticItem &&
        inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        std::cout << "Inventory is full!\n";
        return false;
    }

    // Add carried items to inventory
    if (!automaticItem)
    {
        if (!addItem(inventory, inventoryCount, itemSymbol))
        {
            std::cout << "Unable to add item!\n";
            return false;
        }
    }

    // Deduct pickup cost
    applyResourceDelta(
        energy, time,
        COST_ITEM_PICKUP_ENERGY,
        COST_ITEM_PICKUP_TIME
    );

    // Apply resource bonuses
    if (itemSymbol == ENT_ENERGY_PACK)
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        std::cout << "Energy Pack collected: +25 Energy\n";
    }
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        std::cout << "Emergency Toolkit collected: +15 Energy\n";
    }
    else if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        std::cout << "Observation Token collected: +15 Time\n";
    }
    else if (itemSymbol == ENT_EMERGENCY_CARD)
    {
        std::cout << "Emergency Access Card collected!\n";
    }
    else
    {
        std::cout << getEntityName(itemSymbol) << " collected!\n";
    }

    // Update objectives and score
    if (itemSymbol == ENT_MASTER_KEY &&
        !objectives[OBJ_MASTER_KEY])
    {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }
    else if (itemSymbol == ENT_FUSE)
    {
        objectives[OBJ_FUSE_COLLECTED] = true;
    }
    else if (itemSymbol == ENT_LIFT_PASS &&
             !objectives[OBJ_LIFT_PASS])
    {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
    }
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        objectives[OBJ_CAT_CARRIER] = true;
    }

    // Remove item from the room
    for (int i = itemIndex; i < entityCount - 1; i++)
    {
        roomEntities[f][r][i] = roomEntities[f][r][i + 1];
    }

    entityCount--;

    std::cout << "Energy: " << energy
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
        std::cout << "Invalid location!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
        return false;

    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        std::cout << "You do not have this item!\n";
        return false;
    }

    // Medical Kit: rescue passenger
    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1)
        {
            std::cout << "Go to F4-R1 to rescue the passenger.\n";
            return false;
        }

        if (objectives[OBJ_PASSENGER_RESCUED])
        {
            std::cout << "Passenger already rescued!\n";
            return false;
        }

        objectives[OBJ_PASSENGER_RESCUED] = true;

        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);

        removeItem(inventory, inventoryCount, itemSymbol);

        std::cout << "Passenger rescued! +100 points\n";
    }

    // Cat Carrier: secure cat
    else if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3)
        {
            std::cout << "Go to F3-R3 to secure the cat.\n";
            return false;
        }

        if (objectives[OBJ_CAT_SECURED])
        {
            std::cout << "Cat already secured!\n";
            return false;
        }

        objectives[OBJ_CAT_SECURED] = true;

        applyScoreDelta(score, SCORE_SECURE_CAT);

        removeItem(inventory, inventoryCount, itemSymbol);

        std::cout << "Cat secured! +100 points\n";
    }

    // Fuse: install at control panel
    else if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            std::cout << "Go to F3-R4 to install the fuse.\n";
            return false;
        }

        if (objectives[OBJ_FUSE_INSTALLED])
        {
            std::cout << "Fuse is already installed!\n";
            return false;
        }

        if (!installFuseControlPanel(
                inventory, inventoryCount,
                objectives, score))
        {
            std::cout << "Fuse installation failed!\n";
            return false;
        }

        std::cout << "Fuse installed successfully!\n";

        if (objectives[OBJ_LIFT_PASS])
        {
            objectives[OBJ_LIFT2_ACTIVE] = true;
            std::cout << "Lift 2 is now operational!\n";
        }
        else
        {
            std::cout << "Collect the Lift Pass to use Lift 2 normally.\n";
        }
    }
    else
    {
        std::cout << "This item cannot be used here.\n";
        return false;
    }

    // Successful use costs one energy and one time
    applyResourceDelta(
        energy, time,
        COST_ITEM_USE_ENERGY,
        COST_ITEM_USE_TIME
    );

    std::cout << "Energy: " << energy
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
        std::cout << "The cabinet is located at F5-R1.\n";
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        std::cout << "Cabinet is already unlocked!\n";
        return false;
    }

    if (!verifyCabinetCode(code, objectives))
    {
        std::cout << "Incorrect code or clues not discovered!\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;

    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    applyScoreDelta(score, SCORE_TRAIN_KEY);

    // Remove cabinet/train-key symbol from room
    int f = currentFloor - 1;
    int r = currentRoom - 1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[f][r][i] == ENT_CABINET_TRAIN_KEY)
        {
            for (int j = i; j < entityCount - 1; j++)
            {
                roomEntities[f][r][j] =
                    roomEntities[f][r][j + 1];
            }

            entityCount--;
            break;
        }
    }

    std::cout << "Cabinet unlocked!\n";
    std::cout << "Train Key obtained! +40 points\n";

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
        std::cout << "Invalid destination!\n";
        return false;
    }

    if (targetFloor == currentFloor &&
        targetRoom == currentRoom)
    {
        std::cout << "You are already in this room!\n";
        return false;
    }

    if (energy <= 0 || time <= 0)
        return false;

    char connectionType = CONN_NONE;

    if (!isDirectlyConnected(
            currentFloor, currentRoom,
            targetFloor, targetRoom,
            horizontalConn, connectionType))
    {
        std::cout << "There is no direct connection to that room!\n";
        return false;
    }

    if (!canTraverse(
            targetFloor, targetRoom,
            connectionType,
            inventory, inventoryCount,
            emergencyTripsLeft, lift2Operational))
    {
        std::cout << "You cannot use this connection!\n";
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

    // Deduct emergency trip only after a successful Lift 2 move
    bool emergencyLiftUse =
        (connectionType == '2' && !lift2Operational);

    if (emergencyLiftUse && emergencyTripsLeft <= 0)
    {
        std::cout << "No emergency lift trips remaining!\n";
        return false;
    }

    applyResourceDelta(energy, time, energyCost, timeCost);

    if (emergencyLiftUse)
    {
        emergencyTripsLeft--;
        std::cout << "Emergency Lift 2 trip used. Trips left: "
                  << emergencyTripsLeft << "\n";
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;

    std::cout << "Movement successful!\n";
    std::cout << "New location: F" << currentFloor
              << "-R" << currentRoom << "\n";

    std::cout << "Energy: " << energy
              << " | Time: " << time << "\n";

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
    std::cout << "\n========================================\n";
    std::cout << "          THE LAST TRAIN\n";
    std::cout << "========================================\n";

    std::cout << "Type HELP to see available commands.\n";

    std::string command;

    while (true)
    {
        if (checkEndConditions(energy, time, objectives))
            break;

        std::cout << "\n----------------------------------------\n";
        std::cout << "Location: F" << playerFloor
                  << "-R" << playerRoom << "\n";

        std::cout << "Energy: " << energy
                  << " | Time: " << time
                  << " | Score: " << score << "\n";

        std::cout << "\nEnter command: ";

        std::cin >> command;

        if (std::cin.eof())
        {
            std::cout << "\nInput ended. Exiting the game.\n";
            break;
        }

        if (!std::cin)
        {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid input. Try again.\n";
            continue;
        }

        // HELP COMMAND
        if (command == "help" || command == "HELP")
        {
            std::cout << "\nAVAILABLE COMMANDS\n";
            std::cout << "HELP                 - Show commands\n";
            std::cout << "STATUS               - Show game status\n";
            std::cout << "INSPECT              - Inspect current room\n";
            std::cout << "MOVE floor room      - Move to another room\n";
            std::cout << "COLLECT symbol       - Collect an item\n";
            std::cout << "USE symbol           - Use an inventory item\n";
            std::cout << "UNLOCK code          - Unlock the cabinet\n";
            std::cout << "PREPARE              - Prepare the train (F5-R2)\n";
            std::cout << "MAP                  - Show the building map\n";
            std::cout << "GOALS                - Show the objectives checklist\n";
            std::cout << "SAVE                 - Save the game to out/savegame.txt\n";
            std::cout << "LOAD                 - Load the game from out/savegame.txt\n";
            std::cout << "QUIT                 - Exit the game\n";
        }

        // STATUS COMMAND
        else if (command == "status" || command == "STATUS")
        {
            std::cout << "\n========== GAME STATUS ==========\n";
            std::cout << "Location: F" << playerFloor
                      << "-R" << playerRoom << "\n";
            std::cout << "Energy: " << energy << "\n";
            std::cout << "Time: " << time << "\n";
            std::cout << "Score: " << score << "\n";

            std::cout << "\nInventory: ";

            if (inventoryCount == 0)
            {
                std::cout << "Empty";
            }
            else
            {
                for (int i = 0; i < inventoryCount; i++)
                {
                    std::cout << inventory[i] << " ";
                }
            }

            std::cout << "\nEmergency lift trips: "
                      << emergencyTripsLeft << "\n";

            std::cout << "Passenger rescued: "
                      << (objectives[OBJ_PASSENGER_RESCUED] ? "Yes" : "No")
                      << "\n";

            std::cout << "Cat secured: "
                      << (objectives[OBJ_CAT_SECURED] ? "Yes" : "No")
                      << "\n";

            std::cout << "Lift 2 active: "
                      << (objectives[OBJ_LIFT2_ACTIVE] ? "Yes" : "No")
                      << "\n";
        }

        // INSPECT COMMAND
        else if (command == "inspect" || command == "INSPECT")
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

        // MOVE COMMAND
        else if (command == "move" || command == "MOVE")
        {
            int targetFloor;
            int targetRoom;

            if (!(std::cin >> targetFloor >> targetRoom))
            {
                std::cout << "Enter a valid floor and room number.\n";
                std::cin.clear();
                std::cin.ignore(
                    std::numeric_limits<std::streamsize>::max(), '\n'
                );
                continue;
            }

            bool lift2Operational =
                objectives[OBJ_FUSE_INSTALLED] &&
                objectives[OBJ_LIFT_PASS];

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

        // COLLECT COMMAND
        else if (command == "collect" || command == "COLLECT")
        {
            char symbol;

            if (!(std::cin >> symbol))
            {
                std::cout << "Enter an item symbol.\n";
                std::cin.clear();
                std::cin.ignore(
                    std::numeric_limits<std::streamsize>::max(), '\n'
                );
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

            // The Emergency Access Card grants three trips
            if (collected && symbol == ENT_EMERGENCY_CARD)
            {
                emergencyTripsLeft = 3;
                std::cout << "Three emergency lift trips granted!\n";
            }
        }

        // USE COMMAND
        else if (command == "use" || command == "USE")
        {
            char symbol;

            if (!(std::cin >> symbol))
            {
                std::cout << "Enter an item symbol.\n";
                std::cin.clear();
                std::cin.ignore(
                    std::numeric_limits<std::streamsize>::max(), '\n'
                );
                continue;
            }

            handleUseCommand(
                symbol,
                playerFloor, playerRoom,
                energy, time, score,
                inventory, inventoryCount,
                objectives
            );

            if (objectives[OBJ_FUSE_INSTALLED] &&
                objectives[OBJ_LIFT_PASS])
            {
                objectives[OBJ_LIFT2_ACTIVE] = true;
            }
        }

        // UNLOCK COMMAND
        else if (command == "unlock" || command == "UNLOCK")
        {
            std::string code;
            std::cin >> code;

            int f = playerFloor - 1;
            int r = playerRoom - 1;

            if (energy <= 0 || time <= 0)
            {
                std::cout << "Not enough resources!\n";
            }
            else
            {
                bool unlocked = handleUnlockCabinetCommand(
                    code.c_str(),
                    playerFloor, playerRoom,
                    objectives, score,
                    roomEntities,
                    entityCounts[f][r]
                );

                if (unlocked)
                {
                    applyResourceDelta(
                        energy, time,
                        COST_ITEM_USE_ENERGY,
                        COST_ITEM_USE_TIME
                    );
                }
            }
        }

        // PREPARE TRAIN COMMAND
        else if (command == "prepare" || command == "PREPARE")
        {
            if (playerFloor != 5 || playerRoom != 2)
            {
                std::cout << "Go to F5-R2 to prepare the train.\n";
            }
            else if (!objectives[OBJ_TRAIN_KEY])
            {
                std::cout << "You need the Train Key!\n";
            }
            else if (!objectives[OBJ_PASSENGER_RESCUED])
            {
                std::cout << "Rescue the passenger first!\n";
            }
            else if (!objectives[OBJ_CAT_SECURED])
            {
                std::cout << "Secure the cat first!\n";
            }
            else if (!objectives[OBJ_FUSE_INSTALLED] ||
                     !objectives[OBJ_LIFT_PASS])
            {
                std::cout << "Restore Lift 2 and collect its pass first!\n";
            }
            else if (energy <= 0 || time <= 0)
            {
                std::cout << "Not enough resources!\n";
            }
            else
            {
                applyResourceDelta(
                    energy, time,
                    COST_ITEM_USE_ENERGY,
                    COST_ITEM_USE_TIME
                );

                objectives[OBJ_TRAIN_PREPARED] = true;
                applyScoreDelta(score, SCORE_PREPARE_TRAIN);

                std::cout << "Train prepared! +100 points\n";

                objectives[OBJ_MISSION_WON] = true;
                applyScoreDelta(score, SCORE_MISSION_VICTORY);

                std::cout << "Mission completed! +100 points\n";
            }
        }

        // MAP COMMAND
        else if (command == "map" || command == "MAP")
        {
            renderAsciiBuilding(playerFloor, playerRoom);
        }

        // GOALS COMMAND
        else if (command == "goals" || command == "GOALS" ||
                 command == "objectives" || command == "OBJECTIVES")
        {
            renderObjectivesChecklist(objectives);
        }

        // SAVE COMMAND
        else if (command == "save" || command == "SAVE")
        {
            if (saveGameStateToFile("out/savegame.txt",
                                    playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives,
                                    emergencyTripsLeft, roomEntities, entityCounts))
                std::cout << "Game saved to out/savegame.txt\n";
            else
                std::cout << "Could not save the game (does the out/ folder exist?).\n";
        }

        // LOAD COMMAND
        else if (command == "load" || command == "LOAD")
        {
            if (loadGameStateFromFile("out/savegame.txt",
                                      playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives,
                                      emergencyTripsLeft, roomEntities, entityCounts))
                std::cout << "Game loaded. You are at F" << playerFloor
                          << "-R" << playerRoom << "\n";
            else
                std::cout << "No valid save file found.\n";
        }

        // QUIT COMMAND
        else if (command == "quit" || command == "QUIT")
        {
            std::cout << "\nYou have exited the simulation.\n";
            break;
        }

        // UNKNOWN COMMAND
        else
        {
            std::cout << "Unknown command. Type HELP for instructions.\n";
        }
    }

    std::cout << "\n========== FINAL GAME STATUS ==========\n";
    std::cout << "Final Score: " << score << "\n";
    std::cout << "Energy: " << energy << "\n";
    std::cout << "Time: " << time << "\n";
    std::cout << "=======================================\n";

    writeGameSummaryReport("out/game_summary.txt", score, energy, time,
                           objectives, objectives[OBJ_MISSION_WON]);
    std::cout << "Summary written to out/game_summary.txt\n";
}
