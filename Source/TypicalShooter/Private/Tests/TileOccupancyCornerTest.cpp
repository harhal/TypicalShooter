// Corner cover (TileOccupancy R7): two walls at 120 degrees along two neighbouring faces of one cell, from their shared
// corner; it stands where both faces open on the arena, takes its cell only and covers its inside from two ways.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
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
			TestTrue(Where + TEXT(": both its faces open on the arena"),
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
	// The corner at the origin, +X out through it: its cell lies towards -X.
	const FTransform Transform;
	ALevelCover* Cover = World.SpawnActorDeferred<ALevelCover>(ALevelCover::StaticClass(), Transform);
	Cover->Length = 230.f;
	Cover->SetKind(ELevelCoverKind::Corner);
	Cover->FinishSpawning(Transform);

	TestEqual(TEXT("Full height"), Cover->GetHeight(), Cover->FullHeight);
	TestEqual(TEXT("Two walls"), Cover->GetFootprints().Num(), 2);
	const FVector Inside(-120.f, 0.f, 170.f);
	TestTrue(TEXT("Covers its inside from beyond one face"), IsBlocked(World, Inside, 30.f));
	TestTrue(TEXT("and from beyond the other"), IsBlocked(World, Inside, -30.f));
	TestTrue(TEXT("and from straight past the point"), IsBlocked(World, Inside, 0.f));
	TestFalse(TEXT("Open from inside its cell"), IsBlocked(World, Inside, 180.f));
	TestFalse(TEXT("Nothing beyond the far end of a wall"), IsBlocked(World, FVector(-170.f, 300.f, 170.f), 30.f));
	return true;
}

#endif
