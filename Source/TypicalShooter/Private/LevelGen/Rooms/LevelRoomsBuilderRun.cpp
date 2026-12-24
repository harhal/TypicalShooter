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

const FRunLevel* ALevelRoomsBuilder::GetRunLevel(const int32 Index) const
{
	if (Run && Index == Run->Levels.Num() && Run->HasFinale())
	{
		return &Run->Finale;
	}
	return Run && Run->Levels.IsValidIndex(Index) ? &Run->Levels[Index] : nullptr;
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
	const FRunLevel* First = GetRunLevel(0);
	if (const ULevelLayoutProfile* Profile = First ? First->LayoutProfile : LayoutProfile)
	{
		Rooms = Profile->Rooms;
	}
	if (!First)
	{
		return;
	}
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
	const FRunLevel* Next = GetRunLevel(LevelNumber + 1);
	if (!Next)
	{
		return MakeRunEndOptions(ExitCount);
	}
	FRandomStream Random = LevelSeeds::MakeStream(Layout.Seed, ELevelSeedStream::RunExits);
	TArray<FLevelParams> Options;
	// Every exit of the last level leads to the finale (RunBiomes R10).
	const bool bToFinale = Next == &Run->Finale;
	const TArray<const ULevelBiome*> Biomes = bToFinale ? RunLevels::PickBiomes(*Next, ExitCount, Random) : PickExitBiomes(*Next, ExitCount, Random);
	for (const ULevelBiome* NextBiome : Biomes)
	{
		FLevelParams& Params = Options.AddDefaulted_GetRef();
		Params.Biome = NextBiome;
		Params.Level = Next->Level;
		Params.Rooms = Next->LayoutProfile ? Next->LayoutProfile->Rooms : Rooms;
		// LevelNumber counts from 0, the shown number of the next level from 1.
		Params.RunLevelNumber = LevelNumber + 1 + 1;
		Params.RunLevelCount = bToFinale ? 0 : Run->Levels.Num(); // the finale's sign: its name alone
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

void ALevelRoomsBuilder::SetUpFinale()
{
	for (ALevelArena* Arena : Arenas)
	{
		if (IsValid(Arena))
		{
			// Not while the arena still runs its fight's end: the run's next level replaces it.
			Arena->GetFightOverDelegate().AddWeakLambda(this, [this](ALevelArena*)
			{
				GetWorldTimerManager().SetTimerForNextTick(this, &ALevelRoomsBuilder::CompleteRun);
			});
		}
	}
}

TArray<FEnemyWave> ALevelRoomsBuilder::MakeFinaleWaves() const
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
