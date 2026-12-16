// Grey box content of arena puzzles (ArenaPuzzles R2, R8), run by -run=ApplyLevelGenContent with the run content:
// trigger prefabs that pass for arena decor (the decor material, tinted by the arena's theme at runtime; lit when
// counted) and the puzzle prefab with its lamps.

#include "LevelGen/LevelGenContentUtils.h"

#if WITH_EDITOR

#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"
#include "LevelGen/Tiles/LevelSlotKind.h"
#include "LevelGen/Tiles/LevelTile.h"

namespace ArenaPuzzlesContentImpl
{
	template <typename T>
	TSoftClassPtr<AActor> MakeTrigger(const TCHAR* Name, UMaterialInterface* Idle, UMaterialInterface* Lit)
	{
		return TSoftClassPtr<AActor>(LevelGenContent::MakePrefab<T>(Name, [Idle, Lit](T& Trigger)
		{
			Trigger.IdleMaterial = Idle;
			Trigger.CountedMaterial = Lit;
		}));
	}
}

TArray<TPair<ELevelSlotKind, TSoftClassPtr<AActor>>> ArenaPuzzlesContent::Make(UMaterialInterface* Decor, UMaterialInterface* Lit)
{
	using namespace ArenaPuzzlesContentImpl;
	TArray<TPair<ELevelSlotKind, TSoftClassPtr<AActor>>> Pieces;
	Pieces.Emplace(ELevelSlotKind::Target, MakeTrigger<AArenaTargetTrigger>(TEXT("BP_PuzzleTrigger_Target"), Decor, Lit));
	Pieces.Emplace(ELevelSlotKind::Destructible, MakeTrigger<AArenaDestructibleTrigger>(TEXT("BP_PuzzleTrigger_Destructible"), Decor, Lit));
	Pieces.Emplace(ELevelSlotKind::Button, MakeTrigger<AArenaButtonTrigger>(TEXT("BP_PuzzleTrigger_Button"), Decor, Lit));
	UClass* Lamps = LevelGenContent::MakePrefab<AArenaPuzzle>(TEXT("BP_ArenaPuzzle"), [](AArenaPuzzle& Puzzle)
	{
		// Lamps: the indicator's own material in the interactive colour (StateIndicators R3a).
		// Readable from across the arena (art direction: contrast).
		Puzzle.LampScale = FVector(0.35f);
		Puzzle.LampSpacing = 60.f;
	});
	Pieces.Emplace(ELevelSlotKind::Lamps, TSoftClassPtr<AActor>(Lamps));
	return Pieces;
}

#endif
