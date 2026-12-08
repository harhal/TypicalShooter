// ALevelRoomsBuilder: the run (Run R2-R5, R7, R8) — the first level's biome and level, the exits' next level parameters,
// the loot and enemy level, the run's end and the next run.

#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "TypicalShooter.h"
#include "LevelGen/LevelBiome.h"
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
	if (!GetRunLevel(LevelNumber))
	{
		return GetShuffledOptions();
	}
	const int32 ExitCount = 1 + Layout.BonusElevators.Num();
	const FRunLevel* Next = GetRunLevel(LevelNumber + 1);
	if (!Next)
	{
		return MakeRunEndOptions(ExitCount);
	}
	FRandomStream Random = LevelRoomsBuilderRun::MakeStream(Layout.Seed, TEXT("RunExits"));
	TArray<FLevelParams> Options;
	for (const ULevelBiome* NextBiome : RunLevels::PickBiomes(*Next, ExitCount, Random))
	{
		FLevelParams& Params = Options.AddDefaulted_GetRef();
		Params.Biome = NextBiome;
		Params.Level = Next->Level;
		Params.Rooms = Rooms;
		Params.RunLevelNumber = LevelNumber + 2;
		Params.RunLevelCount = Run->Levels.Num();
	}
	return Options.IsEmpty() ? GetShuffledOptions() : Options;
}

TArray<FLevelParams> ALevelRoomsBuilder::MakeRunEndOptions(const int32 ExitCount) const
{
	FLevelParams End;
	End.Rooms = Rooms;
	End.RunLevelCount = Run->Levels.Num();
	End.bEndsRun = true;
	TArray<FLevelParams> Options;
	Options.Init(End, ExitCount);
	return Options;
}

void ALevelRoomsBuilder::CompleteRun()
{
	UE_LOG(LogTypicalShooter, Log, TEXT("Run completed: %d levels, run seed %d"), LevelNumber + 1, RunSeed);
	RunCompleted.Broadcast();
	OnRunCompleted.Broadcast();
	// Positive, never 0 (0 = random).
	RunSeed = FMath::Max(1, static_cast<int32>(HashCombine(GetTypeHash(RunSeed), GetTypeHash(FStringView(TEXT("NextRun")))) & 0x7fffffff));
	LevelNumber = 0;
	StartRun();
	GenerateAndBuild(RunSeed);
}

void ALevelRoomsBuilder::FillRunBuildInfo()
{
	BuildInfo.RunLevelNumber = Run ? LevelNumber + 1 : 0;
	BuildInfo.Level = DifficultyLevel;
}

int32 ALevelRoomsBuilder::GetLootLevel() const
{
	const int32 Level = Run ? DifficultyLevel : (Biome ? Biome->LootLevel : 1);
	return FMath::Clamp(Level, RunLevels::MinLevel, RunLevels::MaxLevel);
}

int32 ALevelRoomsBuilder::GetEnemyLevel() const
{
	return Run ? FMath::Clamp(DifficultyLevel, RunLevels::MinLevel, RunLevels::MaxLevel) : 1;
}
