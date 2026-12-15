// Slums content (SlumsBiome R6): DA_Biome_Slums — the test halls' room styles (encounters, puzzles) copied into the slums
// tiles and materials, the slums theme — and the run's first level in the slums.

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "Run/RunDefinition.h"
#include "UI/Style/ItemIcons.h"

namespace SlumsBiomeImpl
{
	const TCHAR* HallsPath = TEXT("/Game/LevelGen/Test/DA_Biome_Test.DA_Biome_Test");
	const TCHAR* RunPath = TEXT("/Game/LevelGen/Run/DA_Run_Default.DA_Run_Default");

	/** Floors by room style: tiles indoors, patterned tiles in the shop, concrete in security arenas, street elsewhere. */
	UMaterialInterface* GetFloor(const ULevelRoomStyle& Style, const SlumsContent::FMaterials& Materials)
	{
		const FString Name = Style.GetName();
		if (Name.Contains(TEXT("Shop")))
		{
			return Materials.Pattern;
		}
		if (Name.Contains(TEXT("RewardRoom")))
		{
			return Materials.Tiles;
		}
		return Name.Contains(TEXT("Security")) ? Materials.Concrete : Materials.Street;
	}

	/** The halls' style in the slums: a copy (DA_<name>_Slums) with the slums tiles (cores of Kind / of the halls style,
	 *  Tiles/DA_TileSet_Slums_<name>) and the slums materials by role. */
	template <typename T>
	const T* MakeSlumsStyle(const T* Halls, const ELevelRoomKind Kind, const ULevelTileSet& Set, const SlumsContent::FMaterials& Materials)
	{
		if (!Halls)
		{
			return nullptr;
		}
		T* Style = CastChecked<T>(LevelGenContent::CopyAsset(*Halls, SlumsContent::AssetPath(TEXT("Styles/") + Halls->GetName() + TEXT("_Slums"))));
		const FString SetPath = SlumsContent::AssetPath(TEXT("Tiles/DA_TileSet_Slums_") + Halls->GetName().RightChop(3));
		// The elevator's set carries the exit tile (BiomeSettings T5), the others their rooms' cores.
		Style->TileSet = Kind == ELevelRoomKind::MainExit ? LevelTilesContent::MakeElevatorSet(Set, SetPath)
			: LevelTilesContent::MakeStyleSet(Set, SetPath, Halls->GetName(), Kind);
		UMaterialInterface* Concrete = Materials.Concrete;
		LevelGenContent::SetMaterialOverrides(*Style, {{ELevelTileRole::Floor, GetFloor(*Halls, Materials)}, {ELevelTileRole::Elevator, Concrete},
			{ELevelTileRole::Cover, Concrete}, {ELevelTileRole::Cover, Concrete}, {ELevelTileRole::Floor, Concrete},
			{ELevelTileRole::Cover, Concrete}});
		HudAssetPackages::Save(*Style);
		return Style;
	}

	void MakeSlumsArenas(TArray<FLevelArenaStyleEntry>& Entries, const ULevelTileSet& Set, const SlumsContent::FMaterials& Materials)
	{
		for (FLevelArenaStyleEntry& Entry : Entries)
		{
			Entry.Style = MakeSlumsStyle(Entry.Style.Get(), ELevelRoomKind::BigArena, Set, Materials);
		}
	}
}

ULevelBiome* SlumsContent::MakeBiome(const ULevelTileSet& Set, const ULevelTheme& Theme, const FMaterials& Materials)
{
	using namespace SlumsBiomeImpl;
	const ULevelBiome* Halls = LoadObject<ULevelBiome>(nullptr, HallsPath);
	if (!Halls)
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no biome %s"), HallsPath);
		return nullptr;
	}
	ULevelBiome* Biome = HudAssetPackages::FindOrCreate<ULevelBiome>(AssetPath(TEXT("DA_Biome_Slums")));
	Biome->DisplayName = INVTEXT("Slums");
	Biome->Icon = ItemIcons::Find(TEXT("Scrap"));
	Biome->LootTable = Halls->LootTable;
	Biome->Theme = &Theme;
	FLevelBiomeRooms& Rooms = Biome->Rooms;
	Rooms = Halls->Rooms;
	Rooms.CorridorStyle = MakeSlumsStyle(Halls->Rooms.CorridorStyle.Get(), ELevelRoomKind::Normal, Set, Materials);
	Rooms.ElevatorStyle = MakeSlumsStyle(Halls->Rooms.ElevatorStyle.Get(), ELevelRoomKind::MainExit, Set, Materials);
	Rooms.ShopStyle = MakeSlumsStyle(Halls->Rooms.ShopStyle.Get(), ELevelRoomKind::Shop, Set, Materials);
	Rooms.RewardRoomStyle = MakeSlumsStyle(Halls->Rooms.RewardRoomStyle.Get(), ELevelRoomKind::Secret, Set, Materials);
	MakeSlumsArenas(Rooms.BigArenaStyles, Set, Materials);
	MakeSlumsArenas(Rooms.SmallArenaStyles, Set, Materials);
	HudAssetPackages::Save(*Biome);
	return Biome;
}

bool SlumsContent::PutIntoRun(const ULevelBiome& Biome)
{
	using namespace SlumsBiomeImpl;
	URunDefinition* Run = LoadObject<URunDefinition>(nullptr, RunPath);
	if (!Run || Run->Levels.IsEmpty())
	{
		UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: no run levels in %s"), RunPath);
		return false;
	}
	// The run starts in the slums; later levels may come back to them.
	Run->Levels[0].Biomes = {{&Biome, 1.f}};
	for (int32 Index = 1; Index < Run->Levels.Num(); ++Index)
	{
		TArray<FRunBiomeEntry>& Biomes = Run->Levels[Index].Biomes;
		if (!Biomes.ContainsByPredicate([&Biome](const FRunBiomeEntry& Entry) { return Entry.Biome == &Biome; }))
		{
			Biomes.Add({&Biome, 1.f});
		}
	}
	HudAssetPackages::Save(*Run);
	return true;
}

#endif
