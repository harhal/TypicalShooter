// The floor prefabs of the grey set and the run's styles (NoConstantsInCode R1-R3): put together in the blueprint; the floor
// fills its hex and ends at it, its grate carries pawns and lets sight, the camera and shots pass.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Hex/HexFaces.h"
#include "TileTestContent.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/Rooms/LevelCorridorOutline.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/TestShooting.h"

namespace LevelTilesFloorContentTest
{
	/** Points of the hex: its middle and near every corner and face. */
	TArray<FVector> GetPoints(const double Circumradius)
	{
		TArray<FVector> Points = {FVector::ZeroVector};
		for (int32 Corner = 0; Corner < HexFaces::Num; ++Corner)
		{
			const FVector2D At = LevelCorridorOutline::GetCorner(Corner);
			const FVector2D Next = LevelCorridorOutline::GetCorner(Corner + 1);
			Points.Add(FVector(At * Circumradius * 0.93, 0.0));
			Points.Add(FVector((At + Next) / 2.0 * Circumradius * 0.95, 0.0));
		}
		return Points;
	}

	/** A pawn's floor is at the cell's height under every one of Points. */
	bool Carries(const UWorld& World, const TArray<FVector>& Points)
	{
		return !Points.ContainsByPredicate([&World](const FVector& Point)
		{
			FHitResult Hit;
			const FVector Up(0.0, 0.0, 100.0);
			return !World.LineTraceSingleByChannel(Hit, Point + Up, Point - Up, ECC_Pawn) || FMath::Abs(Hit.ImpactPoint.Z) > 1.0;
		});
	}

	bool IsSeenAcross(const AActor& Actor, const double Length)
	{
		TInlineComponentArray<UStaticMeshComponent*> Meshes(&Actor);
		return Meshes.ContainsByPredicate([Length](const UStaticMeshComponent* Mesh)
		{
			const FVector Size = Mesh->Bounds.GetBox().GetSize();
			return Mesh->GetVisibleFlag() && Size.X > Length && Size.Y > Length;
		});
	}

	bool Passes(const UWorld& World, const TArray<FVector>& Points, const ECollisionChannel Channel, const FCollisionResponseParams& Responses)
	{
		return !Points.ContainsByPredicate([&](const FVector& Point)
		{
			FHitResult Hit;
			const FVector Up(0.0, 0.0, 100.0);
			return World.SweepSingleByChannel(Hit, Point + Up, Point - Up, FQuat::Identity, Channel, FCollisionShape::MakeSphere(5.f), FCollisionQueryParams(), Responses);
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesFloorContentTest, "TypicalShooter.LevelTiles.FloorContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesFloorContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesFloorContentTest;
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::Floor);
	TestTrue(TEXT("The run's styles have floors"), Prefabs.Num() > 1);
	const UPrimitiveComponent* Shot = Cast<UPrimitiveComponent>(GetDefault<ATestShotProjectile>()->GetRootComponent());
	if (!TestNotNull(TEXT("The projectile's collision"), Shot))
	{
		return false;
	}
	ShootingTest::FWorldFixture Fixture(true);
	const UWorld& World = *Fixture.World;
	const double Circumradius = FLevelRoomGeometry::FromSettings().TileSize / UE_SQRT_3;
	const TArray<FVector> Points = GetPoints(Circumradius);
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab));
		ALevelTilePrefabActor* Floor = Fixture.World->SpawnActor<ALevelTilePrefabActor>(Prefab, FTransform::Identity);
		if (!TestNotNull(Name + TEXT(" is a tile prefab"), Floor))
		{
			continue;
		}
		TestTrue(Name + TEXT(" fills its hex"), Carries(World, Points));
		TestFalse(Name + TEXT(" ends at it"), Carries(World, {FVector(LevelCorridorOutline::GetCorner(1) * Circumradius * 1.08, 0.0)}));
		TestFalse(Name + TEXT(" stops sight"), Passes(World, {FVector(60.0, 40.0, 0.0)}, ECC_Visibility, FCollisionResponseParams()));

		FLevelTilePrefabContext Context;
		Context.Variant = ELevelTileVariant::Grate;
		Floor->SetTileContext(Context);
		TestTrue(Name + TEXT(": its grate is seen across the hex"), IsSeenAcross(*Floor, Circumradius));
		TestTrue(Name + TEXT(": its grate carries pawns"), Carries(World, Points));
		TestTrue(Name + TEXT(": sight passes the grate"), Passes(World, Points, ECC_Visibility, FCollisionResponseParams()));
		TestTrue(Name + TEXT(": the camera passes the grate"), Passes(World, Points, ECC_Camera, FCollisionResponseParams()));
		TestTrue(Name + TEXT(": shots pass the grate"), Passes(World, Points, Shot->GetCollisionObjectType(), FCollisionResponseParams(Shot->GetCollisionResponseToChannels())));
		Floor->Destroy();
	}
	return true;
}

#endif
