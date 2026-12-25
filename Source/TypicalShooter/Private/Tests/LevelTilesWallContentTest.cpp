// The wall and door prefabs of the grey set and the run's styles (NoConstantsInCode R1-R3, TileActor R15): put together in the
// blueprint; a wall closes its face up to the next layer and is a low railing with a gap over an overlook, an open door lets a
// player pass and its frame closes the rest of the face.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelDoorTestContent.h"
#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"

namespace LevelTilesWallContentTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	/** A piece at the origin stops a pawn crossing its face at Y / Z. */
	bool Blocks(const UWorld& World, const double Y, const double Z)
	{
		FHitResult Hit;
		return World.LineTraceSingleByChannel(Hit, FVector(150.0, Y, Z), FVector(-150.0, Y, Z), ECC_Pawn);
	}

	bool IsClosed(const UWorld& World, const double HalfWidth, const double From, const double To)
	{
		bool bClosed = true;
		for (const double Y : {-HalfWidth, -HalfWidth / 2.0, 0.0, HalfWidth / 2.0, HalfWidth})
		{
			for (const double Z : {From, (From + To) / 2.0, To})
			{
				bClosed &= Blocks(World, Y, Z);
			}
		}
		return bClosed;
	}

	ALevelTileActor* Spawn(FAutomationTestBase& Test, UWorld& World, UClass* Prefab)
	{
		Test.TestTrue(Prefab->GetName() + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(World, Prefab));
		ALevelTileActor* Actor = World.SpawnActor<ALevelTileActor>(Prefab, FTransform::Identity);
		Test.TestNotNull(Prefab->GetName() + TEXT(" is a tile prefab"), Actor);
		return Actor;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesWallContentTest, "TypicalShooter.LevelTiles.WallContent", LevelTilesWallContentTest::Flags)
bool FLevelTilesWallContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesWallContentTest;
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::Wall);
	TestTrue(TEXT("The run's styles have walls"), Prefabs.Num() > 1);
	ShootingTest::FWorldFixture Fixture(true);
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const double HalfFace = Geometry.TileSize / UE_SQRT_3 / 2.0;
	for (UClass* Prefab : Prefabs)
	{
		ALevelTileActor* Wall = Spawn(*this, *Fixture.World, Prefab);
		if (!Wall)
		{
			continue;
		}
		const FString Name = Prefab->GetName();
		TestTrue(Name + TEXT(" closes its face"), IsClosed(*Fixture.World, HalfFace, 5.0, Geometry.LayerHeight - 5.0));
		FLevelTileContext Context;
		Context.Variant = ELevelTileVariant::Overlook;
		Wall->SetTileContext(Context);
		TestTrue(Name + TEXT(": a railing at the sides of an overlook"), Blocks(*Fixture.World, HalfFace * 0.7, 50.0) && Blocks(*Fixture.World, HalfFace * -0.7, 50.0));
		TestFalse(Name + TEXT(": a gap in its middle"), Blocks(*Fixture.World, 0.0, 50.0));
		TestFalse(Name + TEXT(": nothing at the height of the eyes"), Blocks(*Fixture.World, HalfFace * 0.7, 160.0));
		Wall->Destroy();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesDoorFrameContentTest, "TypicalShooter.LevelTiles.DoorFrameContent", LevelTilesWallContentTest::Flags)
bool FLevelTilesDoorFrameContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesWallContentTest;
	const TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::Door);
	TestTrue(TEXT("The run's styles have doors"), Prefabs.Num() > 1);
	ShootingTest::FWorldFixture Fixture(true);
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	const double HalfFace = Geometry.TileSize / UE_SQRT_3 / 2.0;
	for (UClass* Prefab : Prefabs)
	{
		ALevelDoor* Door = LevelDoorTest::Spawn(*Fixture.World, ELevelDoorState::Open, FTransform::Identity, Prefab);
		const FString Name = Prefab->GetName();
		FHitResult Hit;
		const FVector Middle(0.0, 0.0, 100.0);
		TestFalse(Name + TEXT(" lets a player pass when open"), Fixture.World->SweepSingleByChannel(Hit, Middle + FVector(200.0, 0.0, 0.0), Middle - FVector(200.0, 0.0, 0.0),
			FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 88.f)));
		TestTrue(Name + TEXT(" is a wall beside the opening"), Blocks(*Fixture.World, HalfFace * 0.9, 150.0) && Blocks(*Fixture.World, HalfFace * -0.9, 150.0));
		TestTrue(Name + TEXT(" is a wall over the opening"), IsClosed(*Fixture.World, HalfFace, Geometry.LayerHeight * 0.75, Geometry.LayerHeight - 5.0));
		Door->Destroy();
	}
	return true;
}

#endif
