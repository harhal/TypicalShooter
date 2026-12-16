// Slums content (SlumsBiome R4): structural tiles — grey pieces of the exact role size (themed by DA_Theme_Slums and the slums room styles)
// dressed with kit meshes. Kit meshes attached to a wall stand along X with their back at Y = 0 and stick out to -Y;
// yaw -90 turns them onto the wall's inner side (-X: the cell the wall belongs to).

#include "LevelGen/Slums/SlumsContent.h"

namespace
{
	TMap<const ULevelTile*, float> GeneratedTileWeights;
}

void SlumsContent::SetGeneratedTileWeight(const ULevelTile& Tile, const float Weight)
{
	GeneratedTileWeights.Add(&Tile, Weight);
}

float SlumsContent::GetGeneratedTileWeight(const ULevelTile& Tile)
{
	return GeneratedTileWeights.FindRef(&Tile);
}

#if WITH_EDITOR

#include "Hex/HexFaces.h"
#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/GreyBox/LevelGreyChamfer.h"
#include "LevelGen/GreyBox/LevelGreyEdge.h"
#include "LevelGen/GreyBox/LevelGreyRamp.h"
#include "LevelGen/GreyBox/LevelGreyTile.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Tiles/LevelTile.h"

namespace SlumsTilesImpl
{
	using SlumsContent::Part;

	/** The inner face of a wall: half its thickness. */
	constexpr double WallFace = -20.0;
	/** Yaw putting a wall-backed kit mesh on the inner face. */
	constexpr double OnWall = -90.0;

	template <typename T>
	UClass* Prefab(const FString& Name, TFunctionRef<void(T&)> Configure)
	{
		return LevelGenContent::MakePrefab<T>(TEXT("BP_Slums_") + Name, Configure, SlumsContent::PrefabFolder());
	}

	UClass* Floor(const FString& Name, TArray<FLevelKitPart> Parts)
	{
		return Prefab<ALevelGreyTile>(Name, [&Parts](ALevelGreyTile& Tile)
		{
			Tile.FaceRise.Init(0, HexFaces::Num);
			// Floors are thin: they are the ceilings of the cells below (as the grey floors).
			Tile.SlabDepth = 40.f;
			Tile.KitParts = MoveTemp(Parts);
		});
	}

	UClass* Wall(const FString& Name, const FVector2D& Doorway, TArray<FLevelKitPart> Parts)
	{
		return Prefab<ALevelGreyEdge>(Name, [&](ALevelGreyEdge& Edge)
		{
			Edge.WallHeight = GetDefault<ULevelGenSettings>()->LayerHeight;
			Edge.Doorway = Doorway;
			Edge.KitParts = MoveTemp(Parts);
		});
	}

	void AddFloors(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		Tiles.Add(MakeTile(TEXT("Floor"), ELevelTileRole::Floor, Floor(TEXT("Floor"), {}), 3.f));
		// Cracked asphalt over the street (a floor's top stays at Z = 0: heaps of rubble are decor).
		Tiles.Add(MakeTile(TEXT("Floor_Cracked"), ELevelTileRole::Floor, Floor(TEXT("Floor_Cracked"),
			{Part(TEXT("BrokenRoad_Tile"), FVector(0.0, 0.0, 1.5), 15.0, FVector::OneVector, false)})));
	}

	void AddWalls(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		Tiles.Add(MakeTile(TEXT("Wall"), ELevelTileRole::Wall, Wall(TEXT("Wall"), FVector2D::ZeroVector, {}), 2.f));
		// A sewer pipe along the top, a drain pipe down to the ground.
		Tiles.Add(MakeTile(TEXT("Wall_Pipes"), ELevelTileRole::Wall, Wall(TEXT("Wall_Pipes"), FVector2D::ZeroVector, {
			Part(TEXT("SewerPipes_Big"), FVector(WallFace - 25.0, 0.0, 470.0), 90.0, FVector(2.3, 1.0, 1.0)),
			Part(TEXT("GutterPipe_BigPipe"), FVector(WallFace - 10.0, 160.0, 290.0), 0.0, FVector(1.0, 1.0, 2.5), false)})));
		// Fuse boxes under a wall lamp.
		Tiles.Add(MakeTile(TEXT("Wall_Fuses"), ELevelTileRole::Wall, Wall(TEXT("Wall_Fuses"), FVector2D::ZeroVector, {
			Part(TEXT("FuseBox_01"), FVector(WallFace, -90.0, 160.0), OnWall),
			Part(TEXT("FuseBox_02"), FVector(WallFace, 20.0, 150.0), OnWall, FVector::OneVector, false),
			Part(TEXT("Lightsource_Wall02"), FVector(WallFace, -30.0, 400.0), OnWall, FVector::OneVector, false)})));
		// An air conditioner box hung on the wall.
		Tiles.Add(MakeTile(TEXT("Wall_AirCon"), ELevelTileRole::Wall, Wall(TEXT("Wall_AirCon"), FVector2D::ZeroVector, {
			Part(TEXT("ExteriorWallAirConditioning"), FVector(WallFace, 110.0, 340.0), OnWall),
			Part(TEXT("GasPipe_BigLine"), FVector(WallFace - 10.0, -60.0, 250.0), 90.0, FVector::OneVector, false)})));
	}

	/** A metal frame round the door opening, on both sides of the wall. */
	TArray<FLevelKitPart> DoorFrame()
	{
		const FVector2D Door = GetDefault<ALevelDoor>()->Size;
		TArray<FLevelKitPart> Parts;
		for (const double Side : {-1.0, 1.0})
		{
			const double X = Side * 26.0;
			for (const double Edge : {-1.0, 1.0})
			{
				Parts.Add(Part(TEXT("ElevatorStructure_MetalColumn01"), FVector(X, Edge * (Door.X / 2.0 + 11.0), Door.Y / 2.0), 0.0,
					FVector(1.0, 1.0, Door.Y / 304.0), false));
			}
			Parts.Add(Part(TEXT("ElevatorStructure_MetalColumn04"), FVector(X, 0.0, Door.Y + 8.0), 90.0, FVector((Door.X + 44.0) / 142.0, 1.0, 1.0), false));
		}
		return Parts;
	}

	void AddPassages(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		Tiles.Add(MakeTile(TEXT("Doorway"), ELevelTileRole::Doorway, Wall(TEXT("Doorway"), GetDefault<ALevelDoor>()->Size, DoorFrame())));
		Tiles.Add(MakeTile(TEXT("Ramp"), ELevelTileRole::Elevator, Prefab<ALevelGreyRamp>(TEXT("Ramp"), [](ALevelGreyRamp&) {})));
		Tiles.Add(MakeTile(TEXT("Chamfer"), ELevelTileRole::Chamfer, Prefab<ALevelGreyChamfer>(TEXT("Chamfer"), [](ALevelGreyChamfer&) {})));
		Tiles.Add(MakeTile(TEXT("Cover"), ELevelTileRole::Cover, ALevelCover::StaticClass()));
		Tiles.Add(MakeTile(TEXT("Pillar"), ELevelTileRole::Pillar, ALevelCover::StaticClass()));
		Tiles.Add(MakeTile(TEXT("Door"), ELevelTileRole::Door, ALevelDoor::StaticClass()));
		Tiles.Add(MakeTile(TEXT("Lift"), ELevelTileRole::Lift, ALevelLift::StaticClass()));
		Tiles.Add(MakeTile(TEXT("ElevatorCab"), ELevelTileRole::ElevatorCab, ALevelElevatorCab::StaticClass()));
	}

	/** Triggers, lamps, mechanisms, offers, containers: the grey tiles' prefabs for now, as tiles of the slums' own. */
	void AddProps(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		for (const ELevelTileRole Role : {ELevelTileRole::PuzzleTarget, ELevelTileRole::PuzzleDestructible, ELevelTileRole::PuzzleButton,
			ELevelTileRole::PuzzleLamps, ELevelTileRole::Mechanism, ELevelTileRole::ShopOffer, ELevelTileRole::Container})
		{
			const FString Name = StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Role));
			const ULevelTile* Grey = LoadObject<ULevelTile>(nullptr, *FString::Printf(TEXT("%s/Tiles/DA_Tile_%s.DA_Tile_%s"), LevelGenContent::Root, *Name, *Name));
			if (Grey)
			{
				Tiles.Add(SlumsContent::MakeTile(Name, Role, Grey->Prefab.LoadSynchronous()));
			}
		}
	}
}

FString SlumsContent::PrefabFolder()
{
	return AssetPath(TEXT("Prefabs"));
}

const ULevelTile* SlumsContent::MakeTile(const FString& Name, const ELevelTileRole Role, UClass* Prefab, const float Weight)
{
	ULevelTile* Tile = HudAssetPackages::FindOrCreate<ULevelTile>(AssetPath(TEXT("Tiles/DA_Tile_Slums_") + Name));
	Tile->Role = Role;
	Tile->Prefab = TSoftClassPtr<AActor>(Prefab);
	SetGeneratedTileWeight(*Tile, Weight);
	HudAssetPackages::Save(*Tile);
	return Tile;
}

void SlumsContent::AddStructureTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles)
{
	using namespace SlumsTilesImpl;
	AddFloors(Tiles);
	AddWalls(Tiles);
	AddPassages(Tiles);
	AddProps(Tiles);
}

#endif
