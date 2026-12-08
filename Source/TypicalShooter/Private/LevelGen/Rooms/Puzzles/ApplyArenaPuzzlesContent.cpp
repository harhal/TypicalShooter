// Grey box content of arena puzzles (ArenaPuzzles R2, R8), run by -run=ApplyLevelGenContent with the run content:
// trigger prefabs that pass for arena decor (the decor material, tinted by the arena's theme at runtime; lit when
// counted) and the puzzle prefab with its lamps.

#include "LevelGen/LevelGenContentUtils.h"

#if WITH_EDITOR

#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"

namespace ArenaPuzzlesContentImpl
{
	template <typename T>
	TSoftClassPtr<AArenaPuzzleTrigger> MakeTrigger(const TCHAR* Name, UMaterialInterface* Idle, UMaterialInterface* Lit)
	{
		return TSoftClassPtr<AArenaPuzzleTrigger>(LevelGenContent::MakePrefab<T>(Name, [Idle, Lit](T& Trigger)
		{
			Trigger.IdleMaterial = Idle;
			Trigger.CountedMaterial = Lit;
		}));
	}
}

void ArenaPuzzlesContent::Fill(FLevelRoomsBiome& Rooms, UMaterialInterface* Decor, UMaterialInterface* Lit, UMaterialInterface* Unlit)
{
	using namespace ArenaPuzzlesContentImpl;
	Rooms.TargetTrigger = MakeTrigger<AArenaTargetTrigger>(TEXT("BP_PuzzleTrigger_Target"), Decor, Lit);
	Rooms.DestructibleTrigger = MakeTrigger<AArenaDestructibleTrigger>(TEXT("BP_PuzzleTrigger_Destructible"), Decor, Lit);
	Rooms.ButtonTrigger = MakeTrigger<AArenaButtonTrigger>(TEXT("BP_PuzzleTrigger_Button"), Decor, Lit);
	Rooms.PuzzleClass = TSoftClassPtr<AArenaPuzzle>(LevelGenContent::MakePrefab<AArenaPuzzle>(TEXT("BP_ArenaPuzzle"), [Lit, Unlit](AArenaPuzzle& Puzzle)
	{
		Puzzle.LitMaterial = Lit;
		Puzzle.UnlitMaterial = Unlit;
		// Readable from across the arena (art direction: contrast).
		Puzzle.LampScale = FVector(0.35f);
		Puzzle.LampSpacing = 60.f;
	}));
}

#endif
