// Editor commandlet that checks every level tile, tile set and tile style of the project (LevelTiles R6).

#include "LevelGen/Tiles/ValidateLevelTilesCommandlet.h"

#include "LevelGen/Rooms/LevelLayoutProfile.h"

#include "PreviewScene.h"
#include "TypicalShooter.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

namespace ValidateLevelTilesCommandlet
{
	struct FTotals
	{
		int32 Assets = 0;
		int32 Errors = 0;
		int32 Warnings = 0;
	};

	void Report(const UObject& Asset, const TArray<FLevelTileIssue>& Issues, FTotals& Totals)
	{
		++Totals.Assets;
		for (const FLevelTileIssue& Issue : Issues)
		{
			if (Issue.Severity == ELevelTileIssueSeverity::Error)
			{
				++Totals.Errors;
				UE_LOG(LogTypicalShooter, Error, TEXT("%s: %s"), *Asset.GetPathName(), *Issue.Message);
			}
			else
			{
				++Totals.Warnings;
				UE_LOG(LogTypicalShooter, Warning, TEXT("%s: %s"), *Asset.GetPathName(), *Issue.Message);
			}
		}
	}

	/** Every asset of class T, loaded. */
	template <typename T>
	TArray<T*> LoadAll(IAssetRegistry& Registry)
	{
		TArray<FAssetData> Found;
		Registry.GetAssetsByClass(T::StaticClass()->GetClassPathName(), Found, true);
		TArray<T*> Assets;
		for (const FAssetData& Data : Found)
		{
			if (T* Asset = Cast<T>(Data.GetAsset()))
			{
				Assets.Add(Asset);
			}
		}
		return Assets;
	}

	/** Every tile blueprint's class, loaded; native and abstract ones are no tiles by themselves. */
	TArray<UClass*> LoadTileClasses(IAssetRegistry& Registry)
	{
		TSet<FTopLevelAssetPath> Paths;
		Registry.GetDerivedClassNames({ALevelTileActor::StaticClass()->GetClassPathName()}, {}, Paths);
		TArray<UClass*> Classes;
		for (const FTopLevelAssetPath& Path : Paths)
		{
			UClass* Class = LoadClass<ALevelTileActor>(nullptr, *Path.ToString());
			if (Class && Class->HasAnyClassFlags(CLASS_CompiledFromBlueprint) && !Class->HasAnyClassFlags(CLASS_Abstract))
			{
				Classes.Add(Class);
			}
		}
		return Classes;
	}
}

int32 UValidateLevelTilesCommandlet::Main(const FString& Params)
{
	using namespace ValidateLevelTilesCommandlet;
	IAssetRegistry& Registry = FAssetRegistryModule::GetRegistry();
	Registry.SearchAllAssets(true);
	FPreviewScene Scene;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	FTotals Totals;
	for (UClass* Tile : LoadTileClasses(Registry))
	{
		Report(*Tile, LevelTileValidation::CheckInWorld(*Scene.GetWorld(), Tile, Geometry), Totals);
	}
	for (const ULevelSlotObject* Object : LoadAll<ULevelSlotObject>(Registry))
	{
		Report(*Object, LevelSlotObjects::CheckInWorld(*Scene.GetWorld(), *Object, Geometry), Totals);
	}
	for (const ULevelTileSet* Set : LoadAll<ULevelTileSet>(Registry))
	{
		Report(*Set, LevelTileValidation::CheckSet(*Set), Totals);
	}
	for (const ULevelRoomStyle* Style : LoadAll<ULevelRoomStyle>(Registry))
	{
		Report(*Style, LevelTileValidation::CheckStyle(*Style), Totals);
	}
	for (const ULevelTheme* Theme : LoadAll<ULevelTheme>(Registry))
	{
		Report(*Theme, LevelTileValidation::CheckTheme(*Theme), Totals);
	}
	for (const ULevelLayoutProfile* Profile : LoadAll<ULevelLayoutProfile>(Registry))
	{
		TArray<FLevelTileIssue> Issues;
		for (const FString& Problem : LevelLayoutProfiles::Check(*Profile))
		{
			Issues.Add({ELevelTileIssueSeverity::Error, Problem});
		}
		Report(*Profile, Issues, Totals);
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ValidateLevelTiles: %d assets, %d errors, %d warnings"), Totals.Assets, Totals.Errors, Totals.Warnings);
	return Totals.Errors > 0 ? 1 : 0;
}
