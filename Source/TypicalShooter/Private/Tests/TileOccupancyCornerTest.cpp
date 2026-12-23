// Corner cover (TileOccupancy R7, R8): two walls at 120 degrees from the middle of its cell to two of its corners; it opens
// on the arena through the two faces between them, takes its cell only and covers its inside from two ways.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelCover.h"
#include "LevelGen/Rooms/LevelRoomCover.h"
#include "LevelRoomsTestFixture.h"

namespace TileOccupancyCornerTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	FLevelRoomsParams MakeCornersOnly()
	{
		FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
		FLevelCoverParams& Cover = Params.Cover;
		Cover.FullWeight = Cover.HalfWeight = Cover.DestructibleFullWeight = Cover.DestructibleHalfWeight = Cover.PillarWeight = 0.f;
		Cover.CornerWeight = 1.f;
		return Params;
	}

	/** A sight line at head height through Through along Dir (yaw, degrees). */
	bool IsBlocked(const UWorld& World, const FVector& Through, const float Yaw)
	{
		const FVector Along = FRotator(0.f, Yaw, 0.f).Vector() * 400.f;
		FHitResult Hit;
		return World.LineTraceSingleByChannel(Hit, Through + Along, Through, ECC_Visibility);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyCornerPlacementTest, "TypicalShooter.TileOccupancy.CornerCover.Placement", LevelRoomsTest::Flags)
bool FTileOccupancyCornerPlacementTest::RunTest(const FString& Parameters)
{
	using namespace TileOccupancyCornerTest;
	const FLevelRoomsParams Params = MakeCornersOnly();
	int32 Corners = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRoomsTest::GenerateWithCover(Params, Seed, 10, Layout))
		{
			continue;
		}
		TSet<FLevelCell> Taken;
		for (const FLevelCoverSpot& Spot : Layout.Covers)
		{
			const FString Where = FString::Printf(TEXT("Seed %d %s / %d"), Seed, *Spot.Cell.ToString(), int32(Spot.Dir));
			TestTrue(Where + TEXT(": only corners"), Spot.IsCorner());
			TestTrue(Where + TEXT(": takes its own cell only"), LevelRooms::GetCoverCells(Spot) == TArray<FLevelCell>{Spot.Cell});
			TestFalse(Where + TEXT(": no other cover in its cell"), Taken.Contains(Spot.Cell));
			Taken.Add(Spot.Cell);
			const int32 Arena = Layout.GetBlockAt(Spot.Cell);
			const int32 Corner = static_cast<int32>(Spot.Dir);
			TestTrue(Where + TEXT(": both faces of its inside open on the arena"),
				Layout.GetBlockAt(LevelCells::GetNeighbor(Spot.Cell, LevelCells::FromIndex(Corner))) == Arena
				&& Layout.GetBlockAt(LevelCells::GetNeighbor(Spot.Cell, LevelCells::FromIndex((Corner + 1) % 6))) == Arena);
			++Corners;
		}
	}
	AddInfo(FString::Printf(TEXT("%d corners on 20 seeds"), Corners));
	TestTrue(TEXT("Corners were placed"), Corners > 20);

	int32 WithDefaults = 0;
	for (int32 Seed = 1; Seed <= 20; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRoomsTest::GenerateWithCover(LevelRoomsTest::MakeParams(), Seed, 10, Layout))
		{
			WithDefaults += Layout.Covers.FilterByPredicate([](const FLevelCoverSpot& Spot) { return Spot.IsCorner(); }).Num();
		}
	}
	AddInfo(FString::Printf(TEXT("%d corners with the default weights"), WithDefaults));
	TestTrue(TEXT("The default weights place corners too"), WithDefaults > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileOccupancyCornerActorTest, "TypicalShooter.TileOccupancy.CornerCover.Actor", TileOccupancyCornerTest::Flags)
bool FTileOccupancyCornerActorTest::RunTest(const FString& Parameters)
{
	using namespace TileOccupancyCornerTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	// In the middle of its cell, +X towards the corner it opens on: walls to the corners at +-60 degrees, as long as the
	// cell's side (Length is the slab's, corner to corner).
	const FTransform Transform;
	ALevelCover* Cover = World.SpawnActorDeferred<ALevelCover>(TileTestContent::GetPrefab(ELevelTileRole::Cover), Transform);
	const float Side = 800.f / UE_SQRT_3;
	Cover->Length = 2.f * Side;
	Cover->SetKind(ELevelCoverKind::Corner);
	Cover->FinishSpawning(Transform);

	TestEqual(TEXT("Full height"), Cover->GetHeight(), Cover->FullHeight);
	TestEqual(TEXT("Two walls"), Cover->GetFootprints().Num(), 2);
	const FVector Inside(150.f, 0.f, 170.f);
	TestTrue(TEXT("Covers its inside from beyond one wall"), IsBlocked(World, Inside, 120.f));
	TestTrue(TEXT("and from beyond the other"), IsBlocked(World, Inside, -120.f));
	TestTrue(TEXT("and from straight past the point"), IsBlocked(World, Inside, 180.f));
	TestFalse(TEXT("Open towards the corner it faces"), IsBlocked(World, Inside, 0.f));
	const FVector2D WallEnd = FVector2D(0.5f, 0.5f * UE_SQRT_3) * Side;
	TestTrue(TEXT("A wall reaches its corner"), IsBlocked(World, FVector(WallEnd * 0.97f, 170.f), -30.f));
	TestFalse(TEXT("but not beyond it"), IsBlocked(World, FVector(WallEnd * 1.1f, 170.f), -30.f));
	return true;
}

#endif
