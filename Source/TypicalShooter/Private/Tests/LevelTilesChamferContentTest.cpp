// The plain chamfer prefabs of the grey set and the run's styles (NoConstantsInCode R1-R3): put together in the blueprint, and
// closing a chamfer of their own kind, as they are, one layer high (ChamferKinds R2-R5). Niches (with a slot) have their own tests.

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
	TArray<UClass*> GetPlainChamfers(const ELevelTileRole Role)
	{
		return RunContentTest::GetPrefabs(Role).FilterByPredicate([](const UClass* Prefab) { return LevelSlots::Collect(Prefab).IsEmpty(); });
	}

	/** A chamfer of the kind: all of its kind are as long. */
	FLevelChamfer GetChamferOf(const ELevelChamferKind Kind)
	{
		for (int32 Mask = 1; Mask < HexFaces::AllFaces; ++Mask)
		{
			for (const FLevelChamfer& Chamfer : LevelCorridorOutline::GetChamfers(Mask))
			{
				if (Chamfer.Kind == Kind)
				{
					return Chamfer;
				}
			}
		}
		return FLevelChamfer();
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
	ShootingTest::FWorldFixture Fixture(true);
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	/** Past its corner a chamfer reaches into the walls it meets, so no gap is left. */
	const double Overlap = 15.0;
	const TPair<ELevelTileRole, ELevelChamferKind> Kinds[] = {{ELevelTileRole::ChamferCorner, ELevelChamferKind::Corner},
		{ELevelTileRole::ChamferHalf, ELevelChamferKind::Half}};
	for (const TPair<ELevelTileRole, ELevelChamferKind>& Kind : Kinds)
	{
		const TArray<UClass*> Prefabs = GetPlainChamfers(Kind.Key);
		TestTrue(TEXT("The run's styles have chamfers of every kind"), Prefabs.Num() > 1);
		const FLevelChamfer Chamfer = GetChamferOf(Kind.Value);
		const FTransform Wall = Geometry.GetChamferTransform(FLevelCell(0, 0, 0), Chamfer, 0);
		const double Half = (Chamfer.End - Chamfer.Start).Size() * Geometry.TileSize / UE_SQRT_3 / 2.0;
		for (UClass* Prefab : Prefabs)
		{
			TestTrue(Prefab->GetName() + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab));
			AActor* Actor = Fixture.World->SpawnActor<AActor>(Prefab, Wall);
			bool bClosed = Actor != nullptr;
			FString Gaps = Actor ? Actor->GetComponentsBoundingBox().ToString() : FString();
			for (const double Along : {-Half - Overlap, 0.0, Half + Overlap})
			{
				for (const double Up : {5.0, Geometry.LayerHeight / 2.0, Geometry.LayerHeight - 5.0})
				{
					const bool bBlocks = Blocks(*Fixture.World, Wall, Along, Up);
					bClosed &= bBlocks;
					if (!bBlocks)
					{
						Gaps += FString::Printf(TEXT(" (along %.0f, up %.0f)"), Along, Up);
					}
				}
			}
			TestTrue(FString::Printf(TEXT("%s closes a %s chamfer, %.0f cm; open at:%s"), *Prefab->GetPathName(), *StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Kind.Key)), Half * 2.0, *Gaps), bClosed);
			if (Actor)
			{
				Actor->Destroy();
			}
		}
	}
	return true;
}

#endif
