// Slums content entry of ApplyLevelGenContent (SlumsBiome R7): theme, tile set, biome, the run's first level,
// workshop map; checks logged.

#include "LevelGen/Slums/SlumsContent.h"
#include "LevelGen/LevelBiome.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace SlumsContentImpl
{
	void GroupTilesByRole(ULevelTileSet& Set, const TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		Set.Roles.Reset();
		for (const ULevelTile* Tile : Tiles)
		{
			if (!Tile)
			{
				continue;
			}
			Set.AddTile(Tile, Tile->IsA<ULevelCoreTile>() ? 1.f : SlumsContent::GetGeneratedTileWeight(*Tile));
		}
	}

	/** Triggers, lamps, mechanisms: the grey objects' prefabs for now, as slot objects of the slums' own. */
	void MakeSlotObjects(ULevelTileSet& Set)
	{
		Set.SlotObjects.Reset();
		const ULevelTileSet* Grey = LoadObject<ULevelTileSet>(nullptr, *FString::Printf(TEXT("%s/Tiles/DA_TileSet_GreyRooms.DA_TileSet_GreyRooms"), LevelGenContent::Root));
		for (const FLevelSlotObjectEntry& Entry : Grey ? Grey->SlotObjects : TArray<FLevelSlotObjectEntry>())
		{
			if (Entry.Object)
			{
				// Two mechanisms, for souls and batteries: the grey name after the kind tells them apart.
				const FString Suffix = Entry.Object->GetName().RightChop(FString(TEXT("DA_Slot_") + LevelSlotObjects::GetKindName(Entry.Object->Kind)).Len());
				Set.AddSlotObject(LevelTilesContent::MakeSlotObject(SlumsContent::AssetPath(TEXT("Tiles/DA_Slot_Slums_")), Entry.Object->Kind,
					Entry.Object->Prefab, Suffix), Entry.Weight);
			}
		}
	}

	void LogIssues(const UObject& Asset, const TArray<FLevelTileIssue>& Issues, int32& Errors)
	{
		for (const FLevelTileIssue& Issue : Issues)
		{
			if (Issue.Severity == ELevelTileIssueSeverity::Error)
			{
				UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: %s: %s"), *Asset.GetName(), *Issue.Message);
				++Errors;
			}
			else
			{
				UE_LOG(LogTypicalShooter, Warning, TEXT("ApplyLevelGenContent: %s: %s"), *Asset.GetName(), *Issue.Message);
			}
		}
	}
}

bool SlumsContent::Apply()
{
	using namespace SlumsContentImpl;
	const FMaterials Materials = MakeMaterials();
	const ULevelTheme* Theme = MakeTheme(Materials);
	ULevelTileSet* Set = HudAssetPackages::FindOrCreate<ULevelTileSet>(AssetPath(TEXT("Tiles/DA_TileSet_Slums")));
	TArray<TObjectPtr<const ULevelTile>> Tiles;
	AddStructureTiles(Tiles);
	AddDecorTiles(Tiles);
	AddCoreTiles(Tiles);
	GroupTilesByRole(*Set, Tiles);
	MakeSlotObjects(*Set);
	HudAssetPackages::Save(*Set);

	int32 Errors = 0;
	// Theme colours on kit-textured materials only: a warning there means a colour is lost.
	LogIssues(*Theme, LevelTileValidation::CheckTheme(*Theme), Errors);
	LogIssues(*Set, LevelTileValidation::CheckSet(*Set), Errors);
	const ULevelBiome* Biome = MakeBiome(*Set, *Theme, Materials);
	if (Biome)
	{
		LogIssues(*Biome, LevelTileValidation::CheckBiome(*Biome), Errors);
	}
	const bool bRun = Biome && PutIntoRun(*Biome);
	const bool bWorkshop = MakeWorkshop(*Set, *Theme, Errors);
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: slums: %d tiles in %s, %d errors"), Set->GetTiles().Num(), *Set->GetName(), Errors);
	return bRun && bWorkshop && Errors == 0;
}

#endif
