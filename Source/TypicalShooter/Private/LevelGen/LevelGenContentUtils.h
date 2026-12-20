// Shared helpers of the level generation content commandlet (editor only): grey box prefab blueprints, maps.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/GreyBox/LevelGreyCores.h"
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

class AEnemyCharacter;
class ULevelBiome;
class ULevelCoreTile;
class ULevelRoomStyle;
class ULevelTheme;
class ULevelSlotObject;
class ULevelTile;
class ULevelTileSet;
class UMaterialInterface;
class URunDefinition;
enum class ELevelRoomKind : uint8;
enum class ELevelTileRole : uint8;
enum class ELevelSlotKind : uint8;

/** The grey box room pieces (LevelRooms R14, R21) the grey tiles are made of. */
struct FLevelGreyPieces
{
	TSoftClassPtr<AActor> Floor;
	/** Elevator, wall, doorway and chamfer pieces. */
	TArray<TPair<ELevelTileRole, TSoftClassPtr<AActor>>> Pieces;
	/** The puzzles' triggers (RunContent::MakePuzzlePrefabs). */
	TArray<TPair<ELevelSlotKind, TSoftClassPtr<AActor>>> PuzzlePieces;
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
	/** The theme material and the puzzle prefabs in it: before the grey set, whose tiles they are. */
	TArray<TPair<ELevelSlotKind, TSoftClassPtr<AActor>>> MakePuzzlePrefabs();

	/**
	 * Over the test biome: the theme material, themes, the grey room styles (arena styles with grey box decor and their
	 * encounters): the templates of the run's styles (RunBiomes R3). DA_Run_Default is made by -run=ApplyBiomesContent.
	 */
	bool Apply(ULevelBiome& Halls, const ULevelTileSet& GreySet, UClass* Boss);
}

namespace LevelTilesContent
{
	/** A tile per grey box piece (Tiles/DA_Tile_*), point tiles, decor, the grey cores: the set DA_TileSet_GreyRooms (LevelTiles R9). */
	ULevelTileSet* MakeGreySet(const FLevelGreyPieces& Pieces);
	/** The elevator set at Path (default: Tiles/DA_TileSet_Elevator_Grey) adds the location transition tile DA_Tile_Exit to
	 *  the shared structural tiles (no cores). */
	ULevelTileSet* MakeElevatorSet(const ULevelTileSet& Base, const FString& Path = FString());

	/** A slot object (BiomeSettings R18): <Prefix><Kind><Suffix>, e.g. Tiles/DA_Slot_Button, DA_Slot_Mechanism_Battery. */
	const ULevelSlotObject* MakeSlotObject(const FString& Prefix, ELevelSlotKind Kind, const TSoftClassPtr<AActor>& Prefab, const FString& Suffix = FString());

	/** The grey catalogue entry whose class is (or is a parent of, for the dressed slums cores) the core's prefab. */
	TOptional<FLevelGreyCoreEntry> FindGreyCore(const ULevelCoreTile& Core);

	/**
	 * A style's own tile set at Path: Base with only the cores of the style (BiomeSettings: a style's set holds its cores) —
	 * catalogue entries built around StyleName, or without a style of their own and of the room Kind.
	 */
	ULevelTileSet* MakeStyleSet(const ULevelTileSet& Base, const FString& Path, const FString& StyleName, ELevelRoomKind Kind);

	/** MakeStyleSet for a grey style: Tiles/DA_TileSet_<StyleName without DA_>. */
	ULevelTileSet* MakeGreyStyleSet(const ULevelTileSet& Base, const FString& StyleName, ELevelRoomKind Kind);

	/** Checks of the set and the themes, the map Lvl_TileWorkshop: the biomes in previews (Foundry: the run's, if made
	 *  already), a tile preview per tile. */
	bool MakeWorkshop(const ULevelTileSet& Set, const ULevelBiome& Halls, const ULevelBiome* Foundry);
}

namespace SlumsContent
{
	/** The slums tiles (SlumsBiome R7): materials, theme, tiles and cores, Lvl_SlumsWorkshop. The run's Slums biome is
	 *  made by -run=ApplyBiomesContent (RunBiomes). */
	bool Apply();
}

namespace ArenaPuzzlesContent
{
	/** Puzzle trigger prefabs (idle = Decor, counted = Lit) and the puzzle prefab BP_ArenaPuzzle (lamp size), by slot kind. */
	TArray<TPair<ELevelSlotKind, TSoftClassPtr<AActor>>> Make(UMaterialInterface* Decor, UMaterialInterface* Lit);
}

#endif
