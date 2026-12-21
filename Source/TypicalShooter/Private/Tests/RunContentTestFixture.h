// The run's content as authored (RunBiomes): DA_Run_Default, its biomes and their room styles. Content tests walk these
// assets and check their rules, whatever they hold after hand edits.

#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "Run/RunDefinition.h"

namespace RunContentTest
{
	inline const TCHAR* RunPath = TEXT("/Game/Levels/Runs/Common/Common/Common/DA_Run_Default.DA_Run_Default");

	inline const URunDefinition* LoadRun()
	{
		return LoadObject<URunDefinition>(nullptr, RunPath);
	}

	/** Biomes of the run's levels (bFinale: the finale's only), each once, in order. */
	inline TArray<const ULevelBiome*> GetBiomes(const URunDefinition& Run, const bool bFinale)
	{
		TArray<const ULevelBiome*> Result;
		const TArray<FRunLevel> Levels = bFinale ? TArray<FRunLevel>{Run.Finale} : Run.Levels;
		for (const FRunLevel& Level : Levels)
		{
			for (const FRunBiomeEntry& Entry : Level.Biomes)
			{
				if (Entry.Biome)
				{
					Result.AddUnique(Entry.Biome);
				}
			}
		}
		return Result;
	}

	/** The room styles a biome uses (set ones, each once). */
	inline TArray<const ULevelRoomStyle*> GetStyles(const ULevelBiome& Biome)
	{
		const FLevelBiomeRooms& Rooms = Biome.Rooms;
		TArray<const ULevelRoomStyle*> Result;
		for (const ULevelRoomStyle* Style : {static_cast<const ULevelRoomStyle*>(Rooms.CorridorStyle.Get()),
			static_cast<const ULevelRoomStyle*>(Rooms.ElevatorStyle.Get()), static_cast<const ULevelRoomStyle*>(Rooms.ShopStyle.Get()),
			Rooms.RewardRoomStyle.Get()})
		{
			if (Style)
			{
				Result.AddUnique(Style);
			}
		}
		for (const TArray<FLevelArenaStyleEntry>* Arenas : {&Rooms.BigArenaStyles, &Rooms.SmallArenaStyles})
		{
			for (const FLevelArenaStyleEntry& Entry : *Arenas)
			{
				if (Entry.Style)
				{
					Result.AddUnique(Entry.Style);
				}
			}
		}
		return Result;
	}

	/** The folder of an asset's package ("" for none). */
	inline FString GetFolder(const UObject* Object)
	{
		return Object ? FPackageName::GetLongPackagePath(Object->GetPackage()->GetName()) : FString();
	}

	/** The content layout scope of an asset (Docs/ContentLayout.md): its folder after /Game/<Domain>/<Type>, i.e.
	 *  "<Tier>/<Biome>/<Room>" - a style's tile set, tiles and prefabs share it in their own type folders. */
	inline FString GetScope(const UObject* Object)
	{
		TArray<FString> Parts;
		GetFolder(Object).ParseIntoArray(Parts, TEXT("/"));
		return Parts.Num() > 3 ? FString::Join(TArrayView<const FString>(Parts).RightChop(3), TEXT("/")) : FString();
	}

	inline FString GetPackage(const UObject* Object)
	{
		return Object ? Object->GetPackage()->GetName() : FString();
	}
}

#endif
