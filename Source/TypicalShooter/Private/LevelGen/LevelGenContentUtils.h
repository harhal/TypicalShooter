// Shared helpers of the level generation content commandlet (editor only): grey box prefab blueprints, maps.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UI/Style/HudAssetPackages.h"

namespace LevelGenContent
{
	inline const TCHAR* Root = TEXT("/Game/LevelGen");

	/** A blueprint of Parent under Folder (default: GreyBox/), compiled; Configure sets its class defaults. */
	template <typename T>
	UClass* MakePrefab(const FString& Name, TFunctionRef<void(T&)> Configure, const FString& Folder = FString())
	{
		const FString PackagePath = Folder.IsEmpty() ? FString::Printf(TEXT("%s/GreyBox/%s"), Root, *Name) : Folder / Name;
		UPackage* Package = CreatePackage(*PackagePath);
		Package->FullyLoad();
		UBlueprint* Blueprint = FindObject<UBlueprint>(Package, *Name);
		if (!Blueprint)
		{
			Blueprint = FKismetEditorUtilities::CreateBlueprint(T::StaticClass(), Package, FName(*Name), BPTYPE_Normal);
			FAssetRegistryModule::AssetCreated(Blueprint);
		}
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Configure(*CastChecked<T>(Blueprint->GeneratedClass->GetDefaultObject()));
		HudAssetPackages::Save(*Blueprint);
		return Blueprint->GeneratedClass;
	}

	/** Sky, lights, a navmesh bounds volume around NavCenter, a player start. */
	void AddEnvironment(UWorld& World, const FVector& NavCenter);

	bool SaveMap(UWorld& World);

	/** A new editor map at Path with the environment (overwrites the file when saved); destroy it with DestroyWorld. */
	UWorld* CreateMap(const TCHAR* Path, const FVector& NavCenter);

	/** Creates the map at Path once (environment + a BuilderClass actor); then Configure on its builders and saves. */
	bool MakeMap(const TCHAR* Path, UClass* BuilderClass, const FVector& NavCenter, TFunctionRef<bool(AActor&)> Configure);
}

class AArenaPuzzleTrigger;
class AEnemyCharacter;
class ULevelBiome;
class ULevelRoomStyle;
class ULevelTheme;
class ULevelTile;
class ULevelTileSet;
class UMaterialInterface;
class URunDefinition;
enum class ELevelRoomKind : uint8;
enum class ELevelTileRole : uint8;

/** The grey box room pieces (LevelRooms R14, R21) the grey tiles are made of. */
struct FLevelGreyPieces
{
	TSoftClassPtr<AActor> Floor;
	/** Elevator, wall, doorway and chamfer pieces. */
	TArray<TPair<ELevelTileRole, TSoftClassPtr<AActor>>> Pieces;
	/** A stronger BP_Enemy: the bonus elevators' boss. */
	UClass* Boss = nullptr;
};

namespace LevelGenContent
{
	/** Materials laid over a style's theme by role (BiomeSettings R4). */
	void SetMaterialOverrides(ULevelRoomStyle& Style, const TArray<TPair<ELevelTileRole, UMaterialInterface*>>& Materials);

	/** The asset at Path made again as T, its properties copied from Source (a biome's style in another biome's tiles). */
	UObject* CopyAsset(const UObject& Source, const FString& Path);
}

namespace LevelRoomsContent
{
	/** The grey box room pieces and the boss stub. */
	FLevelGreyPieces MakePieces();

	/** Creates / updates the map Lvl_Rooms: its builder plays Run (none = Biome alone). */
	bool MakeMap(ULevelBiome& Biome, const URunDefinition* Run);
}

namespace RunContent
{
	/**
	 * Over the test biome: the theme material, themes, the grey room styles (arena styles with grey box decor and their
	 * encounters), a second biome and DA_Run_Default (Run R18). Returns the run, nullptr on failure.
	 */
	const URunDefinition* Apply(ULevelBiome& Halls, const ULevelTileSet& GreySet, UClass* Boss);
}

namespace LevelTilesContent
{
	/** A tile per grey box piece (Tiles/DA_Tile_*), point tiles, decor, the grey cores: the set DA_TileSet_GreyRooms (LevelTiles R9). */
	ULevelTileSet* MakeGreySet(const FLevelGreyPieces& Pieces);
	/** The elevator set adds the location transition tile to the shared structural tiles. */
	ULevelTileSet* MakeElevatorSet(const ULevelTileSet& Base);

	/** Checks of the set and the themes, the map Lvl_TileWorkshop: both biomes in previews, a tile preview per tile. */
	bool MakeWorkshop(const ULevelTileSet& Set, const ULevelBiome& Halls, const ULevelBiome& Foundry);
}

namespace SlumsContent
{
	/** The slums biome (SlumsBiome R7): materials, style, tiles, DA_Biome_Slums, the run's first level, Lvl_SlumsWorkshop. */
	bool Apply();
}

namespace ArenaPuzzlesContent
{
	struct FTriggers
	{
		TSoftClassPtr<AArenaPuzzleTrigger> Target;
		TSoftClassPtr<AArenaPuzzleTrigger> Destructible;
		TSoftClassPtr<AArenaPuzzleTrigger> Button;
	};

	/** Puzzle trigger prefabs (idle = Decor, counted = Lit) for the arena styles, the puzzle prefab BP_ArenaPuzzle (lamp
	 *  size; ULevelGenSettings::PuzzleClass points at it). */
	FTriggers Make(UMaterialInterface* Decor, UMaterialInterface* Lit);
}

#endif
