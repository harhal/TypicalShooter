// The plain chamfer prefabs of the grey set and the run's styles (NoConstantsInCode R1-R3): put together in the blueprint, and
// closing their corner at every length and height the builder gives them. Niches (with a slot) have their own tests.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "Hex/HexFaces.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelSlots.h"

namespace LevelTilesChamferContentTest
{
	TArray<UClass*> GetPlainChamfers()
	{
		return RunContentTest::GetPrefabs(ELevelTileRole::ChamferCorner).FilterByPredicate([](const UClass* Prefab) { return LevelSlots::Collect(Prefab).IsEmpty(); });
	}

	/** One chamfer of each length a corridor can have. */
	TArray<FLevelChamfer> GetLengths()
	{
		TArray<FLevelChamfer> Result;
		for (int32 Mask = 1; Mask < HexFaces::AllFaces; ++Mask)
		{
			for (const FLevelChamfer& Chamfer : LevelCorridorOutline::GetChamfers(Mask))
			{
				const double Length = (Chamfer.End - Chamfer.Start).Size();
				if (!Result.ContainsByPredicate([Length](const FLevelChamfer& Other) { return FMath::IsNearlyEqual((Other.End - Other.Start).Size(), Length, 1e-3); }))
				{
					Result.Add(Chamfer);
				}
			}
		}
		return Result;
	}

	/** The wall stops a line across it at Along / Up from its middle on the floor, in world units. */
	bool Blocks(const UWorld& World, const FTransform& Wall, const double Along, const double Up)
	{
		const FTransform Unscaled(Wall.GetRotation(), Wall.GetLocation());
		FHitResult Hit;
		return World.LineTraceSingleByChannel(Hit, Unscaled.TransformPosition(FVector(150.0, Along, Up)),
			Unscaled.TransformPosition(FVector(-150.0, Along, Up)), ECC_Pawn);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesChamferContentTest, "TypicalShooter.LevelTiles.ChamferContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesChamferContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesChamferContentTest;
	const TArray<UClass*> Prefabs = GetPlainChamfers();
	const TArray<FLevelChamfer> Lengths = GetLengths();
	TestTrue(TEXT("The run's styles have chamfers"), Prefabs.Num() > 1);
	TestTrue(TEXT("Corridors have chamfers of several lengths"), Lengths.Num() > 1);
	ShootingTest::FWorldFixture Fixture(true);
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	/** Past its corner a chamfer reaches into the walls it meets, so no gap is left. */
	const double Overlap = 15.0;
	for (UClass* Prefab : Prefabs)
	{
		TestTrue(Prefab->GetName() + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab));
		for (const FLevelChamfer& Chamfer : Lengths)
		{
			for (const int32 Layers : {1, 2})
			{
				const FTransform Wall = Geometry.GetChamferTransform(FLevelCell(0, 0, 0), Chamfer, Layers);
				AActor* Actor = Fixture.World->SpawnActor<AActor>(Prefab, Wall);
				const double Half = (Chamfer.End - Chamfer.Start).Size() * Geometry.TileSize / UE_SQRT_3 / 2.0;
				const double Top = Geometry.LayerHeight * Layers;
				bool bClosed = Actor != nullptr;
				for (const double Along : {-Half - Overlap, 0.0, Half + Overlap})
				{
					for (const double Up : {5.0, Top / 2.0, Top - 5.0})
					{
						bClosed &= Blocks(*Fixture.World, Wall, Along, Up);
					}
				}
				TestTrue(FString::Printf(TEXT("%s closes %.0f cm, %d layers"), *Prefab->GetName(), Half * 2.0, Layers), bClosed);
				if (Actor)
				{
					Actor->Destroy();
				}
			}
		}
	}
	return true;
}

#endif
