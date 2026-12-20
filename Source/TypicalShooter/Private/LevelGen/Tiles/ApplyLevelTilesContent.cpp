// ApplyLevelGenContent: the grey tiles and their set, style sets over it, the tile workshop map (LevelTiles R9).

#include "TypicalShooter.h"

#if WITH_EDITOR

#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/GreyBox/LevelGreyCores.h"
#include "LevelGen/GreyBox/LevelGreyLaserProps.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/GreyBox/LevelGreySpawnHatch.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelStructureTile.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelBatteryMechanism.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelStylePreview.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/LevelTheme.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Shop/LevelShopOffer.h"

namespace LevelTilesContentImpl
{
	const TCHAR* WorkshopPath = TEXT("/Game/LevelGen/Lvl_TileWorkshop");
	/** Workshop layout: style previews side by side, tile previews in a row in front of them. */
	const FVector FoundryOffset(0.0, 9000.0, 0.0);
	const FVector TileRowStart(-6000.0, -3000.0, 0.0);
	const FVector TileStep(0.0, 1600.0, 0.0);

	FString AssetPath(const FString& Name)
	{
		return FString::Printf(TEXT("%s/Tiles/%s"), LevelGenContent::Root, *Name);
	}

	/** Tile name from its prefab. */
	FString TileName(const TSoftClassPtr<AActor>& Prefab)
	{
		FString Name = Prefab.GetAssetName();
		Name.RemoveFromEnd(TEXT("_C"));
		Name.RemoveFromStart(TEXT("BP_GreyRoom_"));
		Name.RemoveFromStart(TEXT("BP_Grey"));
		Name.RemoveFromStart(TEXT("BP_"));
		return Name;
	}

	ULevelTile* MakeTile(const FString& Name, const ELevelTileRole Role, const TSoftClassPtr<AActor>& Prefab)
	{
		ULevelTile* Tile = HudAssetPackages::FindOrCreate<ULevelTile>(AssetPath(TEXT("DA_Tile_") + Name));
		Tile->Role = Role;
		Tile->Prefab = Prefab;
		HudAssetPackages::Save(*Tile);
		return Tile;
	}

	/** A tile per grey box piece. */
	TArray<TObjectPtr<const ULevelTile>> MakeTiles(const FLevelGreyPieces& Pieces)
	{
		TArray<TObjectPtr<const ULevelTile>> Tiles;
		Tiles.Add(MakeTile(TileName(Pieces.Floor), ELevelTileRole::Floor, Pieces.Floor));
		for (const TPair<ELevelTileRole, TSoftClassPtr<AActor>>& Piece : Pieces.Pieces)
		{
			Tiles.Add(MakeTile(TileName(Piece.Value), Piece.Key, Piece.Value));
		}
		Tiles.Add(MakeTile(TEXT("Cover"), ELevelTileRole::Cover, TSoftClassPtr<AActor>(ALevelCover::StaticClass())));
		Tiles.Add(MakeTile(TEXT("Pillar"), ELevelTileRole::Pillar, TSoftClassPtr<AActor>(ALevelCover::StaticClass())));
		Tiles.Add(MakeTile(TEXT("Door"), ELevelTileRole::Door, TSoftClassPtr<AActor>(ALevelDoor::StaticClass())));
		Tiles.Add(MakeTile(TEXT("ElevatorCab"), ELevelTileRole::ElevatorCab, TSoftClassPtr<AActor>(ALevelElevatorCab::StaticClass())));
		Tiles.Add(MakeTile(TEXT("ShopOffer"), ELevelTileRole::ShopOffer, TSoftClassPtr<AActor>(ALevelShopOffer::StaticClass())));
		return Tiles;
	}

	/** A grey core of the catalogue as a core tile: DA_Core_<Name> (LevelGenerationRules B1). */
	const ULevelTile* MakeCore(const FLevelGreyCoreEntry& Entry)
	{
		ULevelCoreTile* Core = HudAssetPackages::FindOrCreate<ULevelCoreTile>(AssetPath(FString(TEXT("DA_Core_")) + Entry.Name));
		Core->Prefab = Entry.Class;
		Core->Cells = Entry.GetCells();
		Core->bAllowsDoorCells = Entry.bAllowsDoorCells;
		HudAssetPackages::Save(*Core);
		return Core;
	}

	/** The grey laser structure (CoreEditor R8): an emitter and a catcher facing each other over a Free cell. */
	const ULevelTile* MakeLaserProps()
	{
		using ERole = ELevelTileCellRole;
		ULevelStructureTile* Structure = HudAssetPackages::FindOrCreate<ULevelStructureTile>(AssetPath(TEXT("DA_Structure_LaserProps")));
		Structure->Cells = {{FHhAxialCoord(0, 0), ERole::Solid}, {FHhAxialCoord(1, 0), ERole::Free}, {FHhAxialCoord(2, 0), ERole::Solid}};
		FLevelStructurePart Emitter;
		Emitter.Prefab = ALevelGreyLaserEmitter::StaticClass();
		FLevelStructurePart Catcher;
		Catcher.Prefab = ALevelGreyLaserCatcher::StaticClass();
		Catcher.Offset = FHhAxialCoord(2, 0);
		Catcher.Facing = 3;
		Structure->Parts = {Emitter, Catcher};
		HudAssetPackages::Save(*Structure);
		return Structure;
	}

	/** Stage B tiles (LevelGenerationRules B1, B4a, B11): point tiles, room decor, corner decor, the grey cores. */
	void AddStageBTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		Tiles.Add(MakeTile(TEXT("SpawnHatch"), ELevelTileRole::SpawnPoint, TSoftClassPtr<AActor>(ALevelGreySpawnHatch::StaticClass())));
		Tiles.Add(MakeTile(TEXT("RewardPodium"), ELevelTileRole::RewardPoint, TSoftClassPtr<AActor>(ALevelGreyRewardPodium::StaticClass())));
		for (const FLevelGreyCoreEntry& Entry : LevelGreyCores::GetCatalogue())
		{
			Tiles.Add(MakeCore(Entry));
		}
		Tiles.Add(MakeLaserProps());
	}

	TArray<FLevelTileSetRole> GroupTilesByRole(const TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		TArray<FLevelTileSetRole> Roles;
		for (const ULevelTile* Tile : Tiles)
		{
			if (!Tile)
			{
				continue;
			}
			FLevelTileSetRole* Role = Roles.FindByPredicate([Tile](const FLevelTileSetRole& Candidate) { return Candidate.Role == Tile->Role; });
			if (!Role)
			{
				Role = &Roles.AddDefaulted_GetRef();
				Role->Role = Tile->Role;
			}
			FLevelTileSetEntry& Entry = Role->Entries.AddDefaulted_GetRef();
			Entry.Tile = Tile;
		Entry.Weight = 1.f;
		}
		return Roles;
	}

	void LogIssues(const UObject& Asset, const TArray<FLevelTileIssue>& Issues, int32& Errors)
	{
		for (const FLevelTileIssue& Issue : Issues)
		{
			const bool bError = Issue.Severity == ELevelTileIssueSeverity::Error;
			Errors += bError ? 1 : 0;
			if (bError)
			{
				UE_LOG(LogTypicalShooter, Error, TEXT("ApplyLevelGenContent: %s: %s"), *Asset.GetName(), *Issue.Message);
			}
			else
			{
				UE_LOG(LogTypicalShooter, Warning, TEXT("ApplyLevelGenContent: %s: %s"), *Asset.GetName(), *Issue.Message);
			}
		}
	}

	template <typename T>
	T* Spawn(UWorld& World, const FVector& Location, const FString& Label)
	{
		T* Actor = World.SpawnActor<T>(T::StaticClass(), FTransform(Location));
		Actor->SetActorLabel(Label);
		return Actor;
	}

	/** Both biomes in style previews, a tile preview per tile of the set. */
	bool MakeWorkshopMap(const ULevelTileSet& Set, const ULevelBiome& Halls, const ULevelBiome* Foundry)
	{
		UWorld* World = LevelGenContent::CreateMap(WorkshopPath, FVector::ZeroVector);
		Spawn<ALevelStylePreview>(*World, FVector::ZeroVector, TEXT("StylePreview_TestHalls"))->Biome = &Halls;
		if (Foundry)
		{
			Spawn<ALevelStylePreview>(*World, FoundryOffset, TEXT("StylePreview_Foundry"))->Biome = Foundry;
		}
		const TArray<TObjectPtr<const ULevelTile>> Tiles = Set.GetTiles();
		for (int32 Index = 0; Index < Tiles.Num(); ++Index)
		{
			const ULevelTile* Tile = Tiles[Index];
			ALevelTilePreview* Preview = Spawn<ALevelTilePreview>(*World, TileRowStart + TileStep * Index, TEXT("TilePreview_") + Tile->GetName());
			Preview->Tile = Tile;
			Preview->Set = &Set;
			Preview->RoomKind = ELevelRoomKind::Corridor;
		}
		// A copy: rebuilt previews spawn their pieces into the level.
		const TArray<TObjectPtr<AActor>> Actors = World->PersistentLevel->Actors;
		for (AActor* Actor : Actors)
		{
			if (Actor && (Actor->IsA<ALevelStylePreview>() || Actor->IsA<ALevelTilePreview>()))
			{
				// Properties were set after spawning: build them again.
				Actor->RerunConstructionScripts();
			}
			if (const ALevelTilePreview* Preview = Cast<ALevelTilePreview>(Actor))
			{
				for (const FString& Issue : Preview->Issues)
				{
					UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: workshop %s: %s"), *Preview->GetActorLabel(), *Issue);
				}
			}
		}
		const bool bSaved = LevelGenContent::SaveMap(*World);
		World->DestroyWorld(false);
		return bSaved;
	}
}

namespace LevelTilesContentImpl
{
	const TCHAR* BatterySuffix = TEXT("_Battery");
	constexpr float BatteryMechanismWeight = 1.5f;
}

ULevelTileSet* LevelTilesContent::MakeGreySet(const FLevelGreyPieces& Pieces)
{
	using namespace LevelTilesContentImpl;
	ULevelTileSet* Set = HudAssetPackages::FindOrCreate<ULevelTileSet>(AssetPath(TEXT("DA_TileSet_GreyRooms")));
	TArray<TObjectPtr<const ULevelTile>> Tiles = MakeTiles(Pieces);
	AddStageBTiles(Tiles);
	Set->Roles = GroupTilesByRole(Tiles);
	Set->SlotObjects.Reset();
	for (const TPair<ELevelSlotKind, TSoftClassPtr<AActor>>& Piece : Pieces.PuzzlePieces)
	{
		Set->AddSlotObject(LevelTilesContent::MakeSlotObject(AssetPath(TEXT("DA_Slot_")), Piece.Key, Piece.Value));
	}
	Set->AddSlotObject(LevelTilesContent::MakeSlotObject(AssetPath(TEXT("DA_Slot_")), ELevelSlotKind::Mechanism, TSoftClassPtr<AActor>(ALevelMechanism::StaticClass())));
	// Batteries are sold, souls are rarer: battery mechanisms come more often (TileStates R34).
	Set->AddSlotObject(LevelTilesContent::MakeSlotObject(AssetPath(TEXT("DA_Slot_")), ELevelSlotKind::Mechanism,
		TSoftClassPtr<AActor>(ALevelBatteryMechanism::StaticClass()), BatterySuffix), BatteryMechanismWeight);
	HudAssetPackages::Save(*Set);
	return Set;
}

namespace LevelTilesContentImpl
{
	/** Whether the builder ever places the role in rooms of Kind: a style's set holds only such roles (BiomeSettings R6b). */
	bool IsPlacedIn(const ELevelTileRole Role, const ELevelRoomKind Kind)
	{
		const bool bArena = Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena;
		switch (Role)
		{
		case ELevelTileRole::Cover:
		case ELevelTileRole::Pillar:
		case ELevelTileRole::SpawnPoint:
			return bArena;
		case ELevelTileRole::RewardPoint:
		case ELevelTileRole::Core:
			return bArena || Kind == ELevelRoomKind::Secret || Kind == ELevelRoomKind::Shop;
		case ELevelTileRole::ShopOffer:
			return Kind == ELevelRoomKind::Shop;
		case ELevelTileRole::Structure:
			// The corridor style's set is made for Normal (corridors, CoreEditor R5).
			return bArena || Kind == ELevelRoomKind::Corridor || Kind == ELevelRoomKind::Normal;
		case ELevelTileRole::ElevatorCab:
			return Kind == ELevelRoomKind::MainExit;
		default:
			return true;
		}
	}
}

const ULevelSlotObject* LevelTilesContent::MakeSlotObject(const FString& Prefix, const ELevelSlotKind Kind, const TSoftClassPtr<AActor>& Prefab,
	const FString& Suffix)
{
	ULevelSlotObject* Object = HudAssetPackages::FindOrCreate<ULevelSlotObject>(Prefix + LevelSlotObjects::GetKindName(Kind) + Suffix);
	Object->Kind = Kind;
	Object->Prefab = Prefab;
	HudAssetPackages::Save(*Object);
	return Object;
}

ULevelTileSet* LevelTilesContent::MakeElevatorSet(const ULevelTileSet& Base, const FString& Path)
{
	using namespace LevelTilesContentImpl;
	ULevelTile* Exit = HudAssetPackages::FindOrCreate<ULevelTile>(AssetPath(TEXT("DA_Tile_Exit")));
	Exit->Role = ELevelTileRole::Exit;
	Exit->Prefab = ALevelExit::StaticClass();
	HudAssetPackages::Save(*Exit);

	ULevelTileSet* Set = HudAssetPackages::FindOrCreate<ULevelTileSet>(Path.IsEmpty() ? AssetPath(TEXT("DA_TileSet_Elevator_Grey")) : Path);
	Set->Roles = Base.Roles;
	Set->Roles.RemoveAll([](const FLevelTileSetRole& Group) { return !IsPlacedIn(Group.Role, ELevelRoomKind::MainExit); });
	Set->AddTile(Exit);
	HudAssetPackages::Save(*Set);
	return Set;
}

TOptional<FLevelGreyCoreEntry> LevelTilesContent::FindGreyCore(const ULevelCoreTile& Core)
{
	const UClass* Prefab = Core.Prefab.LoadSynchronous();
	for (const FLevelGreyCoreEntry& Entry : LevelGreyCores::GetCatalogue())
	{
		if (Prefab && Prefab->IsChildOf(Entry.Class))
		{
			return Entry;
		}
	}
	return {};
}

ULevelTileSet* LevelTilesContent::MakeStyleSet(const ULevelTileSet& Base, const FString& Path, const FString& StyleName,
	const ELevelRoomKind Kind)
{
	ULevelTileSet* Set = HudAssetPackages::FindOrCreate<ULevelTileSet>(Path);
	Set->Roles = Base.Roles;
	// Puzzles and mechanisms are in arenas and corridors only.
	const bool bHosts = Kind == ELevelRoomKind::BigArena || Kind == ELevelRoomKind::SmallArena || Kind == ELevelRoomKind::Corridor || Kind == ELevelRoomKind::Normal;
	Set->SlotObjects = bHosts ? Base.SlotObjects : TArray<FLevelSlotObjectEntry>();
	for (FLevelTileSetRole& Group : Set->Roles)
	{
		if (Group.Role != ELevelTileRole::Core)
		{
			continue;
		}
		Group.Entries.RemoveAll([&](const FLevelTileSetEntry& Entry)
		{
			const ULevelCoreTile* Core = Cast<ULevelCoreTile>(Entry.Tile);
			const TOptional<FLevelGreyCoreEntry> Grey = Core ? FindGreyCore(*Core) : TOptional<FLevelGreyCoreEntry>();
			return !Grey || (Grey->Style ? StyleName != Grey->Style : !Grey->Kinds.Contains(Kind));
		});
	}
	Set->Roles.RemoveAll([Kind](const FLevelTileSetRole& Group)
	{
		return Group.Entries.IsEmpty() || !LevelTilesContentImpl::IsPlacedIn(Group.Role, Kind);
	});
	HudAssetPackages::Save(*Set);
	return Set;
}

ULevelTileSet* LevelTilesContent::MakeGreyStyleSet(const ULevelTileSet& Base, const FString& StyleName, const ELevelRoomKind Kind)
{
	const FString Path = LevelTilesContentImpl::AssetPath(TEXT("DA_TileSet_") + StyleName.RightChop(3));
	return MakeStyleSet(Base, Path, StyleName, Kind);
}

bool LevelTilesContent::MakeWorkshop(const ULevelTileSet& Set, const ULevelBiome& Halls, const ULevelBiome* Foundry)
{
	using namespace LevelTilesContentImpl;
	int32 Errors = 0;
	LogIssues(Set, LevelTileValidation::CheckSet(Set), Errors);
	for (const ULevelBiome* Biome : {&Halls, Foundry})
	{
		if (!Biome)
		{
			continue;
		}
		if (Biome->Theme)
		{
			LogIssues(*Biome->Theme, LevelTileValidation::CheckTheme(*Biome->Theme), Errors);
		}
		LogIssues(*Biome, LevelTileValidation::CheckBiome(*Biome), Errors);
	}
	const bool bWorkshop = MakeWorkshopMap(Set, Halls, Foundry);
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyLevelGenContent: %d tiles in %s, %d errors"), Set.GetTiles().Num(), *Set.GetName(), Errors);
	return bWorkshop && Errors == 0;
}

#endif
