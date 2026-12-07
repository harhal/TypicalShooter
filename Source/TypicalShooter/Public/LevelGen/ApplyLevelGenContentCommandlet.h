// Editor commandlet that generates the grey box content of level generation (Docs/Features/LevelGeneration.md,
// iteration 11), so it stays reproducible without hand edits:
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyLevelGenContent -unattended -nopause
// - /Game/LevelGen/GreyBox: tile prefabs (ALevelGreyTile: flat, ramp) and edge pieces (ALevelGreyEdge: walls per floor
//   difference, ledge with steps and a drop nav link, border, entrance / exit gates) as blueprints;
// - /Game/LevelGen/Test: tile templates, edge set and biome DA_Biome_Test (waves of 2 / 3 / 4 BP_Enemy,
//   BP_ItemsContainer with DA_LootTable_TestCrate);
// - /Game/LevelGen/Lvl_Generated: sky, lights, a navmesh bounds volume and an ALevelBuilder with the Test biome
//   (created once; later runs only re-point the builder at the biome);
// - layered levels (LevelRooms, ApplyLevelRoomsContent.cpp): BP_GreyRoom_* pieces, DA_Biome_Test.Rooms (arena waves,
//   the BP_Boss stub) and /Game/LevelGen/Lvl_Rooms with an ALevelRoomsBuilder.
// Prints the template set validator report for the biome; fails (returns 1) if it finds problems.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ApplyLevelGenContentCommandlet.generated.h"

UCLASS()
class TYPICALSHOOTER_API UApplyLevelGenContentCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
