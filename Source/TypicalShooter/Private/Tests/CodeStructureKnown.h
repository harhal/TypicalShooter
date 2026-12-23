// Violations of the structure rules older than their checks (CodeStructureTest.cpp). An entry may only shrink; a fixed one is
// removed. Never add an entry or raise a number to make a test pass: split the code instead.

#pragma once

#include "Tests/CodeStructureScan.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CodeStructureKnown
{
	/** Files longer than the limit -> lines. */
	inline CodeStructure::FMeasures LongFiles()
	{
		return {
			{TEXT("TypicalShooter/Private/LevelGen/Rooms/LevelRoomsBuilder.cpp"), 515},
			{TEXT("TypicalShooter/Private/Tests/ArenaPuzzlesFlowTest.cpp"), 430},
			{TEXT("TypicalShooter/Private/Tests/InventoryUIFlowTest.cpp"), 511},
			{TEXT("TypicalShooter/Private/Tests/LevelRoomsBuilderTest.cpp"), 403},
			{TEXT("TypicalShooter/Private/UI/Slate/InventoryGrid.cpp"), 506},
			{TEXT("TypicalShooter/Public/LevelGen/Rooms/LevelRoomsBuilder.h"), 502},
			{TEXT("TypicalShooter/TypicalShooterPlayerController.cpp"), 675},
		};
	}

	/** Classes spread over several .cpp files -> number of files. */
	inline CodeStructure::FMeasures SpreadClasses()
	{
		return {
			{TEXT("AEnemyAIController"), 4},
			{TEXT("AEnemyCharacter"), 2},
			{TEXT("AEnemyImpDrone"), 3},
			{TEXT("ALevelArena"), 2},
			{TEXT("ALevelRoomsBuilder"), 16},
			{TEXT("ATypicalShooterPlayerController"), 2},
			{TEXT("FBalanceLabModel"), 2},
			{TEXT("FLevelPieceSpawner"), 3},
			{TEXT("SInventoryGrid"), 5},
			{TEXT("ULevelRoomStyle"), 2},
			{TEXT("ULevelTileSet"), 2},
		};
	}

	/** Systems that include each other -> includes in the rarer direction. */
	inline CodeStructure::FMeasures MutualSystems()
	{
		return {
			{TEXT("Animation <-> GameLoop"), 1},
			{TEXT("Animation <-> Shooting"), 2},
			{TEXT("Enemies <-> LevelGen"), 9},
			{TEXT("Enemies <-> Shooting"), 1},
			{TEXT("GameLoop <-> UI"), 3},
			{TEXT("Grenade <-> PowerGrid"), 1},
			{TEXT("LevelGen <-> Run"), 1},
			{TEXT("LevelGen <-> Shop"), 1},
			{TEXT("LevelGen <-> StateIndicators"), 3},
			{TEXT("PowerGrid <-> Shield"), 4},
			{TEXT("PowerGrid <-> Shooting"), 4},
			{TEXT("PowerGrid <-> UI"), 2},
			{TEXT("Shield <-> Shooting"), 1},
			{TEXT("Shooting <-> Stats"), 1},
			{TEXT("Shooting <-> UI"), 1},
			{TEXT("Stats <-> UI"), 1},
		};
	}

	/** Folders with constant numbers and strings -> how many; lower the number in the commit that moves some out. */
	inline CodeStructure::FMeasures Constants()
	{
		return {
			{TEXT("TypicalShooter"), 88},
			{TEXT("TypicalShooter/Animation"), 36},
			{TEXT("TypicalShooter/Curses"), 17},
			{TEXT("TypicalShooter/Enemies"), 72},
			{TEXT("TypicalShooter/Enemies/Coordination"), 37},
			{TEXT("TypicalShooter/Enemies/Cover"), 26},
			{TEXT("TypicalShooter/Enemies/Tactics"), 17},
			{TEXT("TypicalShooter/Enemies/Types"), 403},
			{TEXT("TypicalShooter/Enemies/WeakSpots"), 20},
			{TEXT("TypicalShooter/GameLoop"), 48},
			{TEXT("TypicalShooter/Grenade"), 15},
			{TEXT("TypicalShooter/Hex"), 1},
			{TEXT("TypicalShooter/Input"), 7},
			{TEXT("TypicalShooter/Interaction"), 10},
			{TEXT("TypicalShooter/Items"), 1},
			{TEXT("TypicalShooter/LevelGen"), 67},
			{TEXT("TypicalShooter/LevelGen/GreyBox"), 139},
			{TEXT("TypicalShooter/LevelGen/Rooms"), 260},
			{TEXT("TypicalShooter/LevelGen/Rooms/Puzzles"), 50},
			{TEXT("TypicalShooter/LevelGen/States"), 20},
			{TEXT("TypicalShooter/LevelGen/Tiles"), 151},
			{TEXT("TypicalShooter/Loot"), 25},
			{TEXT("TypicalShooter/Meta"), 1},
			{TEXT("TypicalShooter/Movement"), 5},
			{TEXT("TypicalShooter/PowerGrid"), 29},
			{TEXT("TypicalShooter/Run"), 8},
			{TEXT("TypicalShooter/Shield"), 3},
			{TEXT("TypicalShooter/Shooting"), 45},
			{TEXT("TypicalShooter/Shop"), 50},
			{TEXT("TypicalShooter/StateIndicators"), 10},
			{TEXT("TypicalShooter/Stats"), 15},
			{TEXT("TypicalShooter/UI"), 56},
			{TEXT("TypicalShooter/UI/CharacterSheet"), 52},
			{TEXT("TypicalShooter/UI/PowerGrid"), 26},
			{TEXT("TypicalShooter/UI/Slate"), 182},
			{TEXT("TypicalShooter/UI/Style"), 35},
			{TEXT("TypicalShooter/UI/Widget"), 29},
			{TEXT("TypicalShooterEditor/BalanceLab"), 367},
			{TEXT("TypicalShooterEditor/LevelTileEditor"), 222},
		};
	}
}

#endif
