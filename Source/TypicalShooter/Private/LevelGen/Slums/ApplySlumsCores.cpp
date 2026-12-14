// Slums content (SlumsBiome R5): room cores — blueprints of the grey cores (their points, trigger slots and footprint) dressed
// with kit parts: a kiosk (shop), a garage stash (reward room), a workshop and a junkyard (big arenas), a sewer outfall
// (small arena). Positions are in the core's frame: the anchor cell's centre on its floor, GetCellOffset for the others.

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/GreyBox/LevelGreyCores.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"

namespace SlumsCoresImpl
{
	using SlumsContent::Part;

	FVector Cell(const int32 Q, const int32 R) { return ALevelGreyCore::GetCellOffset(Q, R); }
	/** Unit direction from the anchor to cell (1, 0), the one across it (left) and their yaws. */
	FVector Along() { return Cell(1, 0).GetSafeNormal(); }
	FVector Across() { return FVector(-Along().Y, Along().X, 0.0); }
	double AlongYaw() { return Along().Rotation().Yaw; }

	template <typename T>
	UClass* Prefab(const FString& Name, TArray<FLevelKitPart> Parts, TFunctionRef<void(T&)> Configure = [](T&) {})
	{
		return LevelGenContent::MakePrefab<T>(TEXT("BP_Slums_Core_") + Name, [&](T& Actor)
		{
			Configure(Actor);
			Actor.KitParts = MoveTemp(Parts);
		}, SlumsContent::PrefabFolder());
	}

	/** DA_Tile_Slums_Core_<Name>: the grey core's footprint and room kinds; the room keeps the biome's styles. */
	const ULevelTile* MakeCore(const FString& Name, const TCHAR* Grey, UClass* Prefab)
	{
		const TArray<FLevelGreyCoreEntry> Catalogue = LevelGreyCores::GetCatalogue();
		const FLevelGreyCoreEntry* Entry = Catalogue.FindByPredicate([Grey](const FLevelGreyCoreEntry& Core) { return FCString::Strcmp(Core.Name, Grey) == 0; });
		ULevelCoreTile* Core = HudAssetPackages::FindOrCreate<ULevelCoreTile>(SlumsContent::AssetPath(TEXT("Tiles/DA_Tile_Slums_Core_") + Name));
		Core->Prefab = TSoftClassPtr<AActor>(Prefab);
		Core->Weight = 1.f;
		Core->Layers = 0;
		Core->RoomKinds = Entry ? Entry->Kinds : TArray<ELevelRoomKind>();
		Core->Footprint = Entry ? Entry->Footprint : TArray<FHhAxialCoord>();
		Core->bAllowsDoorCells = Entry && Entry->bAllowsDoorCells;
		Core->Styles.Reset();
		HudAssetPackages::Save(*Core);
		return Core;
	}

	/** Kiosk: the grey counter (x 170..270) under a long counter table, shelves behind, a tin roof on scaffold poles. */
	TArray<FLevelKitPart> Kiosk()
	{
		TArray<FLevelKitPart> Parts = {
			Part(TEXT("CounterTable"), FVector(220.0, 0.0, 0.0), 90.0, FVector(0.87, 1.1, 1.13)),
			Part(TEXT("Counter"), FVector(330.0, 0.0, 0.0), 90.0, FVector(0.9, 1.0, 1.0), false),
			Part(TEXT("MetalRoof"), FVector(240.0, 0.0, 290.0), 0.0, FVector(1.4, 1.2, 1.0), false),
			Part(TEXT("PaperBox_01"), FVector(260.0, 310.0, 0.0), 15.0),
			Part(TEXT("PaperBox_03"), FVector(250.0, -310.0, 0.0), -10.0),
			Part(TEXT("Lightsource_RoofShort"), FVector(160.0, 0.0, 288.0), 0.0, FVector::OneVector, false)};
		for (const double Side : {-1.0, 1.0})
		{
			Parts.Add(Part(TEXT("WallMetalScaffold_Set02"), FVector(150.0, Side * 255.0, 0.0), 0.0, FVector::OneVector, false));
		}
		return Parts;
	}

	/** Garage stash: the grey safe (x -10..90) behind a metal locker front, a gate behind, the reward on a workbench. */
	TArray<FLevelKitPart> Garage()
	{
		return {
			Part(TEXT("Wall_MetalInfrastructure"), FVector(-10.0, 0.0, 0.0), -90.0, FVector(0.8, 1.0, 0.5)),
			Part(TEXT("GarageDoor_01"), FVector(110.0, 0.0, 0.0), 90.0, FVector(0.75, 1.0, 0.6)),
			Part(TEXT("MetalTable_Open"), FVector(-110.0, 0.0, 0.0), 90.0),
			Part(TEXT("ToolBox_Pos01"), FVector(-110.0, 60.0, 102.0), 80.0, FVector::OneVector, false),
			Part(TEXT("WeldingMachine_Pos02"), FVector(-60.0, 130.0, 0.0), 200.0),
			Part(TEXT("CarTire_01"), FVector(-30.0, -150.0, 0.0)),
			Part(TEXT("CarTire_02"), FVector(-30.0, -150.0, 26.0), 40.0)};
	}

	/** Reward points of a grey core's blueprint defaults at the native grey core's places + Offset (the reward on a table). */
	template <typename T>
	void LiftRewards(T& Actor, const FVector& Offset)
	{
		TArray<ULevelRewardPointComponent*> Points;
		Actor.GetComponents(Points);
		TArray<ULevelRewardPointComponent*> Grey;
		GetDefault<T>()->GetComponents(Grey);
		for (ULevelRewardPointComponent* Point : Points)
		{
			ULevelRewardPointComponent* const* Native = Grey.FindByPredicate([Point](const ULevelRewardPointComponent* Other) { return Other->GetFName() == Point->GetFName(); });
			if (Native)
			{
				Point->SetRelativeLocation((*Native)->GetRelativeLocation() + Offset);
			}
		}
	}

	/** Workshop: the grey beam (anchor to cell (2, 0), 140 wide, 80 high) as a row of metal benches; machines beside it. */
	TArray<FLevelKitPart> Workshop()
	{
		TArray<FLevelKitPart> Parts;
		const FVector End = Cell(2, 0);
		const int32 Benches = 10;
		for (int32 Index = 0; Index < Benches; ++Index)
		{
			const FVector At = FMath::Lerp(FVector::ZeroVector, End, (Index + 0.5) / Benches);
			Parts.Add(Part(TEXT("MetalTable_Open"), At, AlongYaw(), FVector(End.Size2D() / Benches / 166.0, 1.8, 0.8)));
		}
		Parts.Add(Part(TEXT("LightMachine_All"), Across() * 260.0, AlongYaw() + 90.0));
		Parts.Add(Part(TEXT("LightMachine_Body"), End - Across() * 260.0, AlongYaw() - 90.0));
		Parts.Add(Part(TEXT("WeldingMachine_Pos01"), Cell(1, 0) + Across() * 180.0 + Along() * 150.0, AlongYaw()));
		Parts.Add(Part(TEXT("ToolBox_Pos02"), Cell(1, 0) - Across() * 170.0 - Along() * 120.0, AlongYaw() + 30.0));
		Parts.Add(Part(TEXT("Lightsource_ProjectorFloor"), End + Along() * 200.0 + Across() * 120.0, AlongYaw() + 200.0, FVector(2.0)));
		Parts.Add(Part(TEXT("PaperBox_03"), -Along() * 200.0 - Across() * 150.0, 30.0));
		return Parts;
	}

	/** Junkyard: the grey altar (160 x 160 x 100) in a soil heap, the obelisks (60 x 60 x 240) as towers of tires. */
	TArray<FLevelKitPart> Junkyard()
	{
		const FVector Centre = (Cell(0, 0) + Cell(1, 0) + Cell(0, 1)) / 3.0;
		TArray<FLevelKitPart> Parts = {Part(TEXT("Dirty01"), Centre, 20.0, FVector(0.9, 1.2, 1.0), false)};
		const FIntPoint Cells[] = {FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1)};
		for (const FIntPoint& Point : Cells)
		{
			const FVector Obelisk = FMath::Lerp(Cell(Point.X, Point.Y), Centre, 0.35);
			for (int32 Tier = 0; Tier < 10; ++Tier)
			{
				Parts.Add(Part(TEXT("CarTire_03"), Obelisk + FVector(0.0, 0.0, Tier * 25.0), Tier * 37.0, FVector(1.1, 1.1, 1.0), Tier == 0));
			}
		}
		// Junk round the heap, off the portals (they stand 120 out from the cell centres).
		const FVector ToFirst = (Cell(0, 0) - Centre).GetSafeNormal2D();
		const FVector ToSecond = (Cell(1, 0) - Centre).GetSafeNormal2D();
		Parts.Add(Part(TEXT("Kitchen_Refrigerator"), Centre + (ToFirst + ToSecond).GetSafeNormal2D() * 260.0, 75.0));
		Parts.Add(Part(TEXT("Cart_01"), Centre - ToFirst * 250.0, 140.0));
		Parts.Add(Part(TEXT("TrafficBarrels"), Centre - ToSecond * 250.0, 10.0));
		Parts.Add(Part(TEXT("Sofa_05"), Centre + (ToFirst - ToSecond).GetSafeNormal2D() * 280.0, 200.0));
		return Parts;
	}

	/** Sewer outfall: the grey desks (across each cell, 320 x 80 x 75) as concrete barriers, a big pipe along, a grate under the reward. */
	TArray<FLevelKitPart> Sewer()
	{
		TArray<FLevelKitPart> Parts;
		for (int32 Index = 0; Index < 2; ++Index)
		{
			Parts.Add(Part(TEXT("Block_01"), Cell(Index, 0), AlongYaw() + 90.0, FVector(1.06, 1.75, 0.95)));
			Parts.Add(Part(TEXT("PlasticBarrel_Open"), Cell(Index, 0) + Across() * 230.0 + Along() * 80.0, 30.0 + Index * 70.0));
		}
		const FVector Pipe = Cell(1, 0) / 2.0 - Across() * 290.0 + FVector(0.0, 0.0, 23.0);
		Parts.Add(Part(TEXT("SewerPipes_Big"), Pipe, AlongYaw(), FVector(4.0, 1.0, 1.0)));
		Parts.Add(Part(TEXT("SewerPipes_Connection"), Pipe - Along() * 400.0, AlongYaw(), FVector::OneVector, false));
		Parts.Add(Part(TEXT("MetalFloor_01"), -Along() * 200.0, AlongYaw() + 90.0, FVector(1.0, 0.6, 1.0), false));
		Parts.Add(Part(TEXT("TrashBag_03"), -Along() * 220.0 + Across() * 180.0, 50.0));
		return Parts;
	}
}

void SlumsContent::AddCoreTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles)
{
	using namespace SlumsCoresImpl;
	Tiles.Add(MakeCore(TEXT("Kiosk"), TEXT("Counter"), Prefab<ALevelGreyCoreCounter>(TEXT("Kiosk"), Kiosk())));
	Tiles.Add(MakeCore(TEXT("Garage"), TEXT("Safe"), Prefab<ALevelGreyCoreSafe>(TEXT("Garage"), Garage(), [](ALevelGreyCoreSafe& Safe)
	{
		// The grey safe's reward stands on the floor in front of it: on the workbench here.
		LiftRewards(Safe, FVector(0.0, 0.0, 102.0));
	})));
	Tiles.Add(MakeCore(TEXT("Workshop"), TEXT("Conference"), Prefab<ALevelGreyCoreConference>(TEXT("Workshop"), Workshop())));
	Tiles.Add(MakeCore(TEXT("Junkyard"), TEXT("Ritual"), Prefab<ALevelGreyCoreRitual>(TEXT("Junkyard"), Junkyard())));
	Tiles.Add(MakeCore(TEXT("Sewer"), TEXT("Accounting"), Prefab<ALevelGreyCoreAccounting>(TEXT("Sewer"), Sewer())));
}

#endif
