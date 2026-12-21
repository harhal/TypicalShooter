// Editor commandlet that generates the grey box content of the generated levels, so it stays reproducible without
// hand edits:
//   UnrealEditor-Cmd.exe <uproject> -run=ApplyLevelGenContent -unattended -nopause
// - /Game/Levels/Biomes/Common/Test/Common/DA_Biome_Test: name, loot (DA_LootTable_TestCrate, junk for the shop);
// - layered levels (LevelRooms, ApplyLevelRoomsContent.cpp): BP_GreyRoom_* pieces, DA_Biome_Test.Rooms (arena waves,
//   the BP_Boss stub) and /Game/Levels/Maps/Common/Common/Common/Lvl_Rooms with an ALevelRoomsBuilder;
// - arena puzzles (ApplyArenaPuzzlesContent.cpp) and the grey room styles (Private/Run/ApplyRunContent.cpp: arena styles,
//   their encounters DA_Encounter_*). Lvl_Rooms plays DA_Run_Default of -run=ApplyBiomesContent, if made already.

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
