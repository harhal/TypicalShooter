// ALevelRoomsBuilder: the run (Run R2-R5, R7, R8, RunBiomes R9) — the first level's biome, level and shape, the exits' next level parameters,
// the loot and enemy level, the run's end and the next run.

#include "Difficulty/DifficultyLevelSettings.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"
#include "GameLoop/RunTravel.h"
#include "GameLoop/RunSession.h"
#include "GameFramework/GameModeBase.h"
#include "TypicalShooter.h"

namespace LevelRoomsBuilderRunPrivate
{
	/** The shape of the run's level Index: its layout profile's (Default without one); the last level has the main exit alone,
	 *  as every lift would end the run (ChapterEnding R7a). */
	FLevelRoomsParams GetRooms(const URunDefinition& Run, const int32 Index, const FLevelRoomsParams& Default)
	{
		const ULevelLayoutProfile* Profile = Run.Levels[Index].LayoutProfile;
		FLevelRoomsParams Rooms = Profile ? Profile->Rooms : Default;
		if (Index == Run.Levels.Num() - 1)
		{
			Rooms.BonusElevatorCount = {0, 0};
		}
		return Rooms;
	}
}

TOptional<FRunLevel> ALevelRoomsBuilder::GetRunLevel(const int32 Index) const
{
	if (!Run || !Run->Levels.IsValidIndex(Index))
	{
		return {};
	}
	const URunSession* Session = URunSession::Get(this);
	return RunLevels::ForChapter(*Run, Index, Session ? Session->GetChapter() : nullptr);
}

int32 ALevelRoomsBuilder::GetStartRunSeed() const
{
	if (Seed != 0)
	{
		return Seed;
	}
	const AGameModeBase* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr;
	const int32 TravelSeed = GameMode ? RunTravel::ParseRunSeed(GameMode->OptionsString) : 0;
	return TravelSeed != 0 ? TravelSeed : FMath::Max(1, FMath::Rand());
}

void ALevelRoomsBuilder::StartRun()
{
	if (URunSession* Session = Run ? URunSession::Get(this) : nullptr)
	{
		Session->PickChapter(Run->Chapters);
	}
	const TOptional<FRunLevel> First = GetRunLevel(0);
	if (!First)
	{
		Rooms = LayoutProfile ? LayoutProfile->Rooms : Rooms;
		return;
	}
	Rooms = LevelRoomsBuilderRunPrivate::GetRooms(*Run, 0, Rooms);
	if (const ULevelBiome* Picked = RunLevels::PickFirstBiome(*First, RunSeed))
	{
		Biome = Picked;
	}
	VisitedBiomes = {Biome};
	DifficultyLevel = First->Level;
}

TArray<FLevelParams> ALevelRoomsBuilder::GetExitOptions() const
{
	if (!GetRunLevel(LevelNumber))
	{
		return GetShuffledOptions();
	}
	const int32 ExitCount = 1 + Layout.BonusElevators.Num();
	const TOptional<FRunLevel> Next = GetRunLevel(LevelNumber + 1);
	if (!Next)
	{
		return MakeRunEndOptions(ExitCount);
	}
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::RunExits);
	TArray<FLevelParams> Options;
	for (const ULevelBiome* NextBiome : PickExitBiomes(*Next, ExitCount, Random))
	{
		FLevelParams& Params = Options.AddDefaulted_GetRef();
		Params.Biome = NextBiome;
		Params.Level = Next->Level;
		Params.Rooms = LevelRoomsBuilderRunPrivate::GetRooms(*Run, LevelNumber + 1, Rooms);
		// LevelNumber counts from 0, the shown number of the next level from 1.
		Params.RunLevelNumber = LevelNumber + 1 + 1;
		Params.RunLevelCount = Run->Levels.Num();
	}
	return Options.IsEmpty() ? GetShuffledOptions() : Options;
}

TArray<const ULevelBiome*> ALevelRoomsBuilder::PickExitBiomes(const FRunLevel& Next, const int32 ExitCount, FRandomStream& Random) const
{
	const TArray<const ULevelBiome*> Visited(VisitedBiomes);
	TArray<const ULevelBiome*> Picked = RunLevels::PickUnvisited(Next, ExitCount, Visited, Random);
	if (!Picked.IsEmpty() && !Picked[0])
	{
		// The way on never breaks: the main exit repeats a biome rather than lead nowhere.
		const TArray<const ULevelBiome*> Any = RunLevels::PickBiomes(Next, 1, Random);
		Picked[0] = Any.IsEmpty() ? nullptr : Any[0];
	}
	return Picked;
}

void ALevelRoomsBuilder::BreakIfLeadsNowhere(ALevelExit& Exit) const
{
	const FLevelParams& Params = Exit.GetNextParams();
	if (Run && !Params.Biome && !Params.bEndsRun)
	{
		Exit.GetStates()->SetBroken(true);
	}
}

const FLevelParams& ALevelRoomsBuilder::GetExitOption(const TArray<FLevelParams>& Options, const int32 ExitIndex)
{
	return Options[ExitIndex % Options.Num()];
}

TArray<TObjectPtr<const ULevelBiome>> ALevelRoomsBuilder::MakeExitBiomes() const
{
	const TArray<FLevelParams> Options = GetExitOptions();
	TArray<TObjectPtr<const ULevelBiome>> Biomes;
	for (int32 Index = 0; Index <= Layout.BonusElevators.Num(); ++Index)
	{
		Biomes.Add(GetExitOption(Options, Index).Biome);
	}
	return Biomes;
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

TArray<FEnemyWave> ALevelRoomsBuilder::MakeBossWaves() const
{
	FEnemyWaveEntry Boss;
	Boss.EnemyClass = GetBossClass();
	Boss.Count = 1;
	FEnemyWave Wave;
	Wave.Enemies.Add(Boss);
	return {Wave};
}

void ALevelRoomsBuilder::CompleteRun()
{
	UE_LOG(LogTypicalShooter, Log, TEXT("Run completed: %d levels, run seed %d"), LevelNumber + 1, RunSeed);
	URunSession* Session = URunSession::Get(this);
	if (Session)
	{
		Session->WinRun();
	}
	RunCompleted.Broadcast();
	OnRunCompleted.Broadcast();
	if (Session && Session->WillReturnToLobby())
	{
		return; // GameLoop R15: the players go to the lobby; no new run here
	}
	// Positive, never 0 (0 = random).
	RunSeed = FMath::Max(1, static_cast<int32>(LevelSeeds::Salt(RunSeed, ELevelSeedStream::NextRun) & MAX_int32));
	LevelNumber = 0;
	StartRun();
	if (Session)
	{
		Session->BeginRun();
	}
	GenerateAndBuild(RunSeed);
}

void ALevelRoomsBuilder::FillRunBuildInfo()
{
	BuildInfo.RunLevelNumber = Run ? LevelNumber + 1 : 0;
	BuildInfo.Level = DifficultyLevel;
}

int32 ALevelRoomsBuilder::GetLootLevel() const
{
	const int32 Level = Run ? DifficultyLevel : GetDefault<ULevelGenSettings>()->DefaultLootLevel;
	return DifficultyLevel::Clamp(Level);
}

int32 ALevelRoomsBuilder::GetEnemyLevel() const
{
	return Run ? DifficultyLevel::Clamp(DifficultyLevel) : 1;
}
