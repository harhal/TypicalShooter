// Slums content (SlumsBiome R4): decor tiles — wall decor (+X towards the wall, about 100 cm of room before it), corner
// decor (+X into the corner), corridor niches (+X into the corridor, the back wall at -Depth), a wall niche, spawn and
// reward points — kit props on bare grey props / the grey point and niche pieces.

#include "LevelGen/Slums/SlumsContent.h"

#if WITH_EDITOR

#include "LevelGen/LevelGenContentUtils.h"
#include "LevelGen/GreyBox/LevelGreyNiche.h"
#include "LevelGen/GreyBox/LevelGreyProp.h"
#include "LevelGen/GreyBox/LevelGreyRewardPodium.h"
#include "LevelGen/GreyBox/LevelGreySpawnHatch.h"
#include "LevelGen/GreyBox/LevelGreyWallNiche.h"
#include "LevelGen/Tiles/LevelTile.h"

namespace SlumsDecorImpl
{
	using SlumsContent::Part;

	template <typename T>
	UClass* Prefab(const FString& Name, TArray<FLevelKitPart> Parts, TFunctionRef<void(T&)> Configure = [](T&) {})
	{
		return LevelGenContent::MakePrefab<T>(TEXT("BP_Slums_") + Name, [&](T& Actor)
		{
			Configure(Actor);
			Actor.KitParts = MoveTemp(Parts);
		}, SlumsContent::PrefabFolder());
	}

	/** Kit props alone: a grey prop without its box. */
	UClass* Props(const FString& Name, TArray<FLevelKitPart> Parts)
	{
		return Prefab<ALevelGreyProp>(Name, MoveTemp(Parts), [](ALevelGreyProp& Prop) { Prop.Size = FVector::ZeroVector; });
	}

	void AddWallDecor(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		const ELevelTileRole Role = ELevelTileRole::Decor;
		Tiles.Add(MakeTile(TEXT("Decor_Trash"), Role, Props(TEXT("Decor_Trash"), {Part(TEXT("TrashBag_01"), FVector(60.0, -60.0, 0.0), 10.0),
			Part(TEXT("TrashBag_03"), FVector(45.0, 25.0, 0.0), 40.0), Part(TEXT("TrashBag_04"), FVector(-5.0, 85.0, 0.0), -20.0),
			Part(TEXT("RecycleBin_01"), FVector(70.0, 120.0, 0.0), 0.0)})));
		Tiles.Add(MakeTile(TEXT("Decor_Barrels"), Role, Props(TEXT("Decor_Barrels"), {Part(TEXT("PlasticBarrel_Close"), FVector(55.0, -50.0, 0.0)),
			Part(TEXT("PlasticBarrel_Close"), FVector(55.0, 30.0, 0.0), 30.0), Part(TEXT("PlasticBarrel_Open"), FVector(-15.0, -10.0, 0.0), 60.0)})));
		Tiles.Add(MakeTile(TEXT("Decor_Boxes"), Role, Props(TEXT("Decor_Boxes"), {Part(TEXT("PaperBox_03"), FVector(60.0, 0.0, 0.0), 90.0),
			Part(TEXT("PaperBox_01"), FVector(60.0, 0.0, 51.0), 80.0), Part(TEXT("PaperBox_02"), FVector(10.0, -75.0, 0.0), 20.0)})));
		Tiles.Add(MakeTile(TEXT("Decor_Tires"), Role, Props(TEXT("Decor_Tires"), {Part(TEXT("CarTire_01"), FVector(50.0, -30.0, 0.0)),
			Part(TEXT("CarTire_02"), FVector(50.0, -30.0, 26.0), 30.0), Part(TEXT("CarTire_01"), FVector(50.0, -30.0, 52.0), 70.0),
			Part(TEXT("CarTire_03"), FVector(-10.0, 70.0, 0.0), 0.0)})));
		Tiles.Add(MakeTile(TEXT("Decor_Sofa"), Role, Props(TEXT("Decor_Sofa"), {Part(TEXT("Sofa_06"), FVector(30.0, 0.0, 0.0), -90.0),
			Part(TEXT("TV"), FVector(-60.0, 150.0, 0.0), 200.0, FVector::OneVector, false)})));
		Tiles.Add(MakeTile(TEXT("Decor_Fridge"), Role, Props(TEXT("Decor_Fridge"), {Part(TEXT("Kitchen_Refrigerator"), FVector(45.0, -40.0, 0.0), 180.0),
			Part(TEXT("PaperBox_02"), FVector(40.0, 70.0, 0.0), 10.0)})));
		Tiles.Add(MakeTile(TEXT("Decor_Traffic"), Role, Props(TEXT("Decor_Traffic"), {Part(TEXT("TrafficBarrels"), FVector(45.0, -50.0, 0.0)),
			Part(TEXT("TrafficAsset_01"), FVector(-30.0, 60.0, 0.0)), Part(TEXT("TrafficAsset_03"), FVector(30.0, 90.0, 0.0))})));
		Tiles.Add(MakeTile(TEXT("Decor_Cart"), Role, Props(TEXT("Decor_Cart"), {Part(TEXT("Cart_01"), FVector(50.0, 0.0, 0.0), 90.0)})));
	}

	void AddCornerDecor(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		const ELevelTileRole Role = ELevelTileRole::CornerDecor;
		Tiles.Add(MakeTile(TEXT("Corner_Gas"), Role, Props(TEXT("Corner_Gas"), {Part(TEXT("GasCapsule_Big"), FVector(70.0, -22.0, 0.0)),
			Part(TEXT("GasCapsule_Big"), FVector(70.0, 22.0, 0.0), 40.0), Part(TEXT("GasCapsule_Small"), FVector(20.0, 0.0, 0.0))})));
		Tiles.Add(MakeTile(TEXT("Corner_Drain"), Role, Props(TEXT("Corner_Drain"), {
			Part(TEXT("GutterPipe_BigPipe"), FVector(110.0, 0.0, 395.0), 0.0, FVector(1.0, 1.0, 1.8), false),
			Part(TEXT("GutterPipe_Down"), FVector(110.0, 0.0, 0.0), 0.0, FVector::OneVector, false),
			Part(TEXT("TrashBag_05"), FVector(55.0, -30.0, 0.0), 30.0)})));
		Tiles.Add(MakeTile(TEXT("Corner_Trash"), Role, Props(TEXT("Corner_Trash"), {Part(TEXT("TrashBag_02"), FVector(80.0, 0.0, 0.0)),
			Part(TEXT("TrashBag_05"), FVector(40.0, -40.0, 0.0), 60.0), Part(TEXT("TrashBag_04"), FVector(40.0, 45.0, 0.0), -30.0)})));
	}

	/** A corridor niche (grey frame in the wall material) with kit on its back wall / floor. */
	UClass* Niche(const FString& Name, TArray<FLevelKitPart> Parts)
	{
		return Prefab<ALevelGreyNiche>(Name, MoveTemp(Parts), [](ALevelGreyNiche& Niche) { Niche.PropSize = FVector::ZeroVector; });
	}

	void AddNiches(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		const double Back = -GetDefault<ALevelGreyNiche>()->Depth;
		// Wall-backed kit on the niche's back wall faces +X: yaw 90.
		Tiles.Add(MakeTile(TEXT("Niche_Fuses"), ELevelTileRole::Niche, Niche(TEXT("Niche_Fuses"), {Part(TEXT("FuseBox_01"), FVector(Back, -20.0, 140.0), 90.0),
			Part(TEXT("FuseBox_03"), FVector(Back, 45.0, 120.0), 90.0, FVector::OneVector, false)})));
		Tiles.Add(MakeTile(TEXT("Niche_AirCon"), ELevelTileRole::Niche, Niche(TEXT("Niche_AirCon"), {
			Part(TEXT("ExteriorWallAirConditioning"), FVector(Back, 0.0, 130.0), 90.0)})));
		Tiles.Add(MakeTile(TEXT("Niche_Lamp"), ELevelTileRole::Niche, Niche(TEXT("Niche_Lamp"), {
			Part(TEXT("Lightsource_Wall01"), FVector(Back, 0.0, 40.0), 90.0, FVector::OneVector, false)})));
		Tiles.Add(MakeTile(TEXT("Niche_Trash"), ELevelTileRole::Niche, Niche(TEXT("Niche_Trash"), {Part(TEXT("TrashBag_01"), FVector(Back + 35.0, -30.0, 0.0), 20.0),
			Part(TEXT("TrashBag_02"), FVector(Back + 40.0, 35.0, 0.0), -40.0)})));
		Tiles.Add(MakeTile(TEXT("Niche_Gas"), ELevelTileRole::Niche, Niche(TEXT("Niche_Gas"), {Part(TEXT("GasCapsule_Big"), FVector(Back + 20.0, -30.0, 0.0)),
			Part(TEXT("GasCapsule_Big"), FVector(Back + 20.0, 30.0, 0.0), 70.0)})));
	}

	void AddPoints(TArray<TObjectPtr<const ULevelTile>>& Tiles)
	{
		using namespace SlumsContent;
		// Enemies climb out of a hatch fenced with traffic cones; rewards stand on a podium among boxes.
		Tiles.Add(MakeTile(TEXT("SpawnHatch"), ELevelTileRole::SpawnPoint, Prefab<ALevelGreySpawnHatch>(TEXT("SpawnHatch"), {
			Part(TEXT("TrafficAsset_03"), FVector(130.0, 130.0, 0.0)), Part(TEXT("TrafficAsset_03"), FVector(-130.0, 130.0, 0.0)),
			Part(TEXT("TrafficAsset_01"), FVector(130.0, -130.0, 0.0))})));
		Tiles.Add(MakeTile(TEXT("RewardPodium"), ELevelTileRole::RewardPoint, Prefab<ALevelGreyRewardPodium>(TEXT("RewardPodium"), {
			Part(TEXT("PaperBox_01"), FVector(0.0, 130.0, 0.0), 80.0), Part(TEXT("PaperBox_03"), FVector(0.0, -130.0, 0.0), 100.0)})));
		Tiles.Add(MakeTile(TEXT("WallNiche"), ELevelTileRole::WallNiche, Prefab<ALevelGreyWallNiche>(TEXT("WallNiche"), {})));
	}
}

void SlumsContent::AddDecorTiles(TArray<TObjectPtr<const ULevelTile>>& Tiles)
{
	using namespace SlumsDecorImpl;
	AddWallDecor(Tiles);
	AddCornerDecor(Tiles);
	AddNiches(Tiles);
	AddPoints(Tiles);
}

#endif
