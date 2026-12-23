// Tests for grated floors (LevelStructures R13): which floors between two blocks become grates, their pieces, and the
// grate's collision (pawns stand on it, sight and shots pass through).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "Components/PrimitiveComponent.h"
#include "TileTestContent.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "Shooting/ShotProjectile.h"
#include "Tests/TestShooting.h"

namespace LevelRoomsGratesTest
{
	/** A floor between two blocks a grate may take: the cell and the one below are blocks' cells, no stairs, no reward room. */
	bool CanBeGrate(const FLevelRoomLayout& Layout, const FLevelCell& Cell)
	{
		const FLevelCell Below = LevelCells::GetNeighbor(Cell, ELevelCellDir::Down);
		const int32 Upper = Layout.GetBlockAt(Cell);
		const int32 Lower = Layout.GetBlockAt(Below);
		return Upper != INDEX_NONE && Lower != INDEX_NONE && Upper != Lower && !Layout.IsStairCell(Cell) && !Layout.IsStairCell(Below)
			&& Layout.Blocks[Upper].Kind != ELevelRoomKind::RewardRoom && Layout.Blocks[Lower].Kind != ELevelRoomKind::RewardRoom;
	}

	int32 CountKind(const TArray<FLevelRoomPiece>& Pieces, const FLevelCell& Cell, const ELevelRoomPieceKind Kind)
	{
		return Pieces.FilterByPredicate([&](const FLevelRoomPiece& Piece) { return Piece.Cell == Cell && Piece.Kind == Kind; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsGratesTest, "TypicalShooter.LevelRooms.Build.Grates", LevelRoomsTest::Flags)
bool FLevelRoomsGratesTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsGratesTest;
	FLevelRoomsParams All = LevelRoomsTest::MakeParams();
	All.GrateShare = 1.f;
	FLevelRoomsParams None = All;
	None.GrateShare = 0.f;
	int32 Grates = 0;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(All, Seed, 10, Layout))
		{
			continue;
		}
		const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			for (const FLevelCell& Cell : Block.Cells)
			{
				const FString Where = FString::Printf(TEXT("Seed %d, %s"), Seed, *Cell.ToString());
				const bool bGrate = Layout.IsGrate(Cell);
				TestEqual(Where + TEXT(": share 1, every floor between two blocks is a grate"), bGrate, CanBeGrate(Layout, Cell));
				Grates += bGrate ? 1 : 0;
				if (bGrate)
				{
					TestEqual(Where + TEXT(": a grate piece"), CountKind(Pieces, Cell, ELevelRoomPieceKind::Grate), 1);
					TestEqual(Where + TEXT(": instead of the floor"), CountKind(Pieces, Cell, ELevelRoomPieceKind::Floor), 0);
				}
			}
		}
		FLevelRoomLayout Solid;
		if (LevelRooms::Generate(None, Seed, 10, Solid))
		{
			TestTrue(FString::Printf(TEXT("Seed %d: share 0, no grates"), Seed), Solid.Grates.IsEmpty());
		}
	}
	TestTrue(TEXT("Some grates"), Grates > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsGrateCollisionTest, "TypicalShooter.LevelRooms.Grate.Collision", LevelRoomsTest::Flags)
bool FLevelRoomsGrateCollisionTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	// The grey floor in the Grate variant (BiomeSettings T2b).
	ALevelTilePrefabActor* Grate = World.SpawnActor<ALevelTilePrefabActor>(TileTestContent::GetPrefab(ELevelTileRole::Floor), FTransform::Identity);
	if (!TestNotNull(TEXT("The grey floor"), Grate))
	{
		return false;
	}
	FLevelTilePrefabContext Context;
	Context.Variant = ELevelTileVariant::Grate;
	Grate->SetTileContext(Context);
	const FVector Above(60.f, 40.f, 200.f);
	const FVector Below(60.f, 40.f, -200.f);
	FHitResult Hit;

	TestFalse(TEXT("Sight passes through (Visibility)"), World.LineTraceSingleByChannel(Hit, Above, Below, ECC_Visibility));
	TestFalse(TEXT("The camera passes through"), World.LineTraceSingleByChannel(Hit, Above, Below, ECC_Camera));

	const FCollisionShape Capsule = FCollisionShape::MakeCapsule(34.f, 88.f);
	const bool bStands = World.SweepSingleByProfile(Hit, Above, Below, FQuat::Identity, TEXT("Pawn"), Capsule);
	TestTrue(TEXT("A pawn stands on it"), bStands);
	TestTrue(TEXT("on its top"), bStands && FMath::IsNearlyEqual(Hit.Location.Z - 88.f, 0.f, 5.f));

	const UPrimitiveComponent* Shot = Cast<UPrimitiveComponent>(GetDefault<ATestShotProjectile>()->GetRootComponent());
	if (TestNotNull(TEXT("The projectile's collision"), Shot))
	{
		FCollisionQueryParams Query;
		const bool bBlocked = World.SweepSingleByChannel(Hit, Above, Below, FQuat::Identity, Shot->GetCollisionObjectType(),
			FCollisionShape::MakeSphere(5.f), Query, FCollisionResponseParams(Shot->GetCollisionResponseToChannels()));
		TestFalse(TEXT("Shots pass through"), bBlocked);
	}
	return true;
}

#endif
