#include "Run/RunLevels.h"

#include "Content/ProblemText.h"
#include "Difficulty/DifficultyLevelSettings.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/KeyCardMountComponent.h"
#include "LevelGen/LevelSeeds.h"
#include "Random/WeightedRandom.h"
#include "Run/RunDefinition.h"
#include "Story/StoryChapter.h"
#include "Story/StoryChapters.h"

namespace RunLevelsPrivate
{
	bool IsUsable(const FRunBiomeEntry& Entry)
	{
		return Entry.Biome != nullptr && Entry.Weight > 0.f;
	}

	bool HasUsableBiome(const FRunLevel& Level)
	{
		return Level.Biomes.ContainsByPredicate(&IsUsable);
	}

	TArray<const FRunBiomeEntry*> UsableEntries(const FRunLevel& Level)
	{
		TArray<const FRunBiomeEntry*> Result;
		for (const FRunBiomeEntry& Entry : Level.Biomes)
		{
			if (IsUsable(Entry))
			{
				Result.Add(&Entry);
			}
		}
		return Result;
	}

	/** The biome is there in Chapter: from the start or since this or an earlier one. */
	bool IsOpen(const URunDefinition& Run, const FRunBiomeEntry& Entry, const UStoryChapter* Chapter)
	{
		const int32 From = Run.Chapters.IndexOfByKey(Entry.FromChapter);
		return !Entry.FromChapter || (From != INDEX_NONE && From <= Run.Chapters.IndexOfByKey(Chapter));
	}

	void ValidateChapterBiomes(const URunDefinition& Run, const int32 Index, TArray<FString>& Problems)
	{
		const TArray<FRunBiomeEntry>& Biomes = Run.Levels[Index].Biomes;
		for (int32 Entry = 0; Entry < Biomes.Num(); ++Entry)
		{
			if (Biomes[Entry].FromChapter && !Run.Chapters.Contains(Biomes[Entry].FromChapter))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("Level %d: biome %d opens in a chapter the run does not have"), Index + 1, Entry + 1));
			}
		}
		for (int32 Chapter = 0; Chapter < Run.Chapters.Num(); ++Chapter)
		{
			if (!HasUsableBiome(RunLevels::ForChapter(Run, Index, Run.Chapters[Chapter])))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("Level %d has no biome in chapter %d"), Index + 1, Chapter + 1));
			}
		}
	}

	void ValidateChapterBosses(const URunDefinition& Run, TArray<FString>& Problems)
	{
		for (int32 Index = 0; Index < Run.Chapters.Num(); ++Index)
		{
			const UStoryChapter* Chapter = Run.Chapters[Index];
			if (Chapter && !Chapter->BossClass.IsNull() && !UKeyCardMountComponent::FindIn(Chapter->BossClass.LoadSynchronous()))
			{
				Problems.Add(PROBLEM_TEXT(TEXT("Chapter %d: its boss %s has no place for the key card (Key Card Mount)"), Index + 1, *Chapter->BossClass.GetAssetName()));
			}
		}
	}

	/** Removes and returns a weighted pick from Pool. */
	const ULevelBiome* TakeWeighted(TArray<const FRunBiomeEntry*>& Pool, FRandomStream& Stream)
	{
		TArray<float> Weights;
		for (const FRunBiomeEntry* Entry : Pool)
		{
			Weights.Add(Entry->Weight);
		}
		const int32 Index = WeightedRandom::PickIndex(Stream, Weights);
		const ULevelBiome* Biome = Pool[Index]->Biome;
		Pool.RemoveAt(Index);
		return Biome;
	}
}

TArray<FString> RunLevels::Validate(const URunDefinition& Run)
{
	TArray<FString> Problems = StoryChapters::Validate(Run.Chapters);
	if (Run.Levels.IsEmpty())
	{
		Problems.Add(PROBLEM_TEXT(TEXT("The run has no levels")));
	}
	for (int32 Index = 0; Index < Run.Levels.Num(); ++Index)
	{
		const FRunLevel& Level = Run.Levels[Index];
		if (!RunLevelsPrivate::HasUsableBiome(Level))
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Level %d has no biome with a positive weight"), Index + 1));
		}
		else
		{
			RunLevelsPrivate::ValidateChapterBiomes(Run, Index, Problems);
		}
		if (Level.Level != DifficultyLevel::Clamp(Level.Level))
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Level %d: level %d is out of %d-%d"), Index + 1, Level.Level, 1, DifficultyLevel::GetMax()));
		}
		if (!Level.LayoutProfile)
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Level %d has no layout profile"), Index + 1));
		}
		if (Level.BossClass.IsNull())
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Level %d has no boss"), Index + 1));
		}
		else if (!UKeyCardMountComponent::FindIn(Level.BossClass.LoadSynchronous()))
		{
			Problems.Add(PROBLEM_TEXT(TEXT("Level %d: its boss %s has no place for the key card (Key Card Mount)"), Index + 1, *Level.BossClass.GetAssetName()));
		}
	}
	RunLevelsPrivate::ValidateChapterBosses(Run, Problems);
	return Problems;
}

FRunLevel RunLevels::ForChapter(const URunDefinition& Run, const int32 Index, const UStoryChapter* Chapter)
{
	FRunLevel Level = Run.Levels[Index];
	Level.Biomes.RemoveAll([&Run, Chapter](const FRunBiomeEntry& Entry) { return !RunLevelsPrivate::IsOpen(Run, Entry, Chapter); });
	if (Chapter && Index == Run.Levels.Num() - 1 && !Chapter->BossClass.IsNull())
	{
		Level.BossClass = Chapter->BossClass;
	}
	return Level;
}

TArray<const ULevelBiome*> RunLevels::PickBiomes(const FRunLevel& Level, const int32 Count, FRandomStream& Stream)
{
	TArray<const ULevelBiome*> Result;
	const TArray<const FRunBiomeEntry*> AllUsable = RunLevelsPrivate::UsableEntries(Level);
	if (AllUsable.IsEmpty())
	{
		return Result;
	}

	TArray<const FRunBiomeEntry*> Pool;
	while (Result.Num() < Count)
	{
		if (Pool.IsEmpty())
		{
			Pool = AllUsable;
		}
		Result.Add(RunLevelsPrivate::TakeWeighted(Pool, Stream));
	}
	return Result;
}

TArray<const ULevelBiome*> RunLevels::PickUnvisited(const FRunLevel& Level, const int32 Count, const TArray<const ULevelBiome*>& Visited,
	FRandomStream& Stream)
{
	TArray<const FRunBiomeEntry*> Pool = RunLevelsPrivate::UsableEntries(Level);
	Pool.RemoveAll([&Visited](const FRunBiomeEntry* Entry) { return Visited.Contains(Entry->Biome); });
	TArray<const ULevelBiome*> Result;
	while (Result.Num() < Count)
	{
		Result.Add(Pool.IsEmpty() ? nullptr : RunLevelsPrivate::TakeWeighted(Pool, Stream));
	}
	return Result;
}

const ULevelBiome* RunLevels::PickFirstBiome(const FRunLevel& First, const int32 RunSeed)
{
	FRandomStream Random = LevelSeeds::MakeStream(RunSeed, ELevelSeedStream::RunFirstBiome);
	const TArray<const ULevelBiome*> Picked = PickBiomes(First, 1, Random);
	return Picked.IsEmpty() ? nullptr : Picked[0];
}
