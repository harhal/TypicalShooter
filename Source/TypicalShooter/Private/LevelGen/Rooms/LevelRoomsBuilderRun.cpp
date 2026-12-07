// ALevelRoomsBuilder: the run (Run R2, R3) — the first level's biome and level, the exits' next level parameters.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"

namespace LevelRoomsBuilderRun
{
	FRandomStream MakeStream(const int32 Seed, const TCHAR* Salt)
	{
		return FRandomStream(HashCombine(GetTypeHash(Seed), GetTypeHash(FStringView(Salt))));
	}
}

const FRunLevel* ALevelRoomsBuilder::GetRunLevel(const int32 Index) const
{
	return Run && Run->Levels.IsValidIndex(Index) ? &Run->Levels[Index] : nullptr;
}

void ALevelRoomsBuilder::StartRun()
{
	const FRunLevel* First = GetRunLevel(0);
	if (!First)
	{
		return;
	}
	FRandomStream Random = LevelRoomsBuilderRun::MakeStream(RunSeed, TEXT("RunFirstBiome"));
	const TArray<const ULevelBiome*> Picked = RunLevels::PickBiomes(*First, 1, Random);
	if (!Picked.IsEmpty())
	{
		Biome = Picked[0];
	}
	DifficultyLevel = First->Level;
}

TArray<FLevelParams> ALevelRoomsBuilder::GetExitOptions() const
{
	const FRunLevel* Next = GetRunLevel(LevelNumber + 1);
	if (!Next)
	{
		return GetShuffledOptions();
	}
	FRandomStream Random = LevelRoomsBuilderRun::MakeStream(Layout.Seed, TEXT("RunExits"));
	TArray<FLevelParams> Options;
	for (const ULevelBiome* NextBiome : RunLevels::PickBiomes(*Next, 1 + Layout.BonusElevators.Num(), Random))
	{
		FLevelParams& Params = Options.AddDefaulted_GetRef();
		Params.Biome = NextBiome;
		Params.Level = Next->Level;
		Params.Rooms = Rooms;
	}
	return Options.IsEmpty() ? GetShuffledOptions() : Options;
}

void ALevelRoomsBuilder::FillRunBuildInfo()
{
	BuildInfo.RunLevelNumber = Run ? LevelNumber + 1 : 0;
	BuildInfo.Level = DifficultyLevel;
}
