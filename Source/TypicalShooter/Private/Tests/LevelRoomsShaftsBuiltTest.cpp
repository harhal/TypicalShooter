// Built elevator shafts (LevelGenerationRules A2): walls over the whole height, a floor only at the bottom, one doorway;
// a cab at the door's layer of the entrance and the main exit, the player standing on the entrance's.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsShaftsBuiltTest
{
	bool HasPiece(const TArray<FLevelRoomPiece>& Pieces, const ELevelRoomPieceKind Kind, const FLevelCell& Cell, const ELevelCellDir Dir)
	{
		const FLevelCell Other = LevelCells::GetNeighbor(Cell, Dir);
		return Pieces.ContainsByPredicate([&](const FLevelRoomPiece& Piece)
		{
			return Piece.Kind == Kind && ((Piece.Cell == Cell && Piece.Dir == Dir) || (Piece.Cell == Other && Piece.Dir == LevelCells::Opposite(Dir)));
		});
	}

	void CheckShaftPieces(FAutomationTestBase& Test, const FLevelRoomLayout& Layout, const TArray<FLevelRoomPiece>& Pieces, const int32 Block)
	{
		const int32 Seed = Layout.Seed;
		int32 Doorways = 0;
		for (const FLevelCell& Cell : Layout.Blocks[Block].Cells)
		{
			const bool bBottom = Cell.Layer == 0;
			const int32 Floors = Pieces.FilterByPredicate([&Cell](const FLevelRoomPiece& Piece)
			{
				return Piece.Cell == Cell && (Piece.Kind == ELevelRoomPieceKind::Floor || Piece.Kind == ELevelRoomPieceKind::Grate);
			}).Num();
			Test.TestEqual(FString::Printf(TEXT("Seed %d, %s: a floor only at the bottom"), Seed, *Cell.ToString()), Floors, bBottom ? 1 : 0);
			for (int32 Face = 0; Face < HexFaces::Num; ++Face)
			{
				const ELevelCellDir Dir = LevelCells::FromIndex(Face);
				const bool bDoorway = HasPiece(Pieces, ELevelRoomPieceKind::Doorway, Cell, Dir);
				Doorways += bDoorway ? 1 : 0;
				Test.TestTrue(FString::Printf(TEXT("Seed %d, %s: face %d closed"), Seed, *Cell.ToString(), Face),
					bDoorway || HasPiece(Pieces, ELevelRoomPieceKind::Wall, Cell, Dir));
			}
		}
		Test.TestEqual(FString::Printf(TEXT("Seed %d: one doorway"), Seed), Doorways, 1);
	}

	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Biome->Rooms.Ramp = Biome->Rooms.Wall = Biome->Rooms.Doorway = Piece;
		Biome->Rooms.Stripe = Biome->Rooms.DoorStripe = Biome->Rooms.Chamfer = Piece;
		return Biome;
	}

	/** Something blocking a pawn right below Location (within Depth). */
	const AActor* FindGround(UWorld& World, const FVector& Location, const float Depth, const AActor* Ignored)
	{
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Ignored);
		return World.LineTraceSingleByChannel(Hit, Location, Location - FVector(0.0, 0.0, Depth), ECC_Pawn, Params) ? Hit.GetActor() : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsPiecesTest, "TypicalShooter.LevelRooms.Shafts.Pieces", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsPiecesTest::RunTest(const FString& Parameters)
{
	FLevelRoomsParams Params = LevelRoomsTest::MakeParams();
	Params.GrateShare = 1.f;
	for (int32 Seed = 1; Seed <= LevelRoomsTest::SeedCount; ++Seed)
	{
		FLevelRoomLayout Layout;
		if (LevelRooms::Generate(Params, Seed, 10, Layout))
		{
			const TArray<FLevelRoomPiece> Pieces = LevelRoomPieces::Collect(Layout);
			LevelRoomsShaftsBuiltTest::CheckShaftPieces(*this, Layout, Pieces, Layout.Entrance);
			LevelRoomsShaftsBuiltTest::CheckShaftPieces(*this, Layout, Pieces, Layout.MainExit);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsShaftsBuiltTest, "TypicalShooter.LevelRooms.Shafts.Built", LevelRoomsTest::Flags)
bool FLevelRoomsShaftsBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsShaftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APlayerController* Controller = World.SpawnActor<APlayerController>();
	APawn* Player = World.SpawnActor<ADefaultPawn>(FVector(0.f, 0.f, 5000.f), FRotator::ZeroRotator);
	Controller->Possess(Player);

	ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
	Builder->Biome = MakeBiome();
	Builder->Seed = 7;
	Builder->bGenerateOnBeginPlay = true;
	Builder->FinishSpawning(FTransform::Identity);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	if (!TestEqual(TEXT("A cab per shaft"), Builder->GetElevatorCabs().Num(), 2))
	{
		return false;
	}
	const int32 Shafts[] = {Layout.Entrance, Layout.MainExit};
	for (int32 Index = 0; Index < 2; ++Index)
	{
		const ALevelElevatorCab* Cab = Builder->GetElevatorCabs()[Index];
		const FVector Floor = Builder->GetGeometry().GetCellLocation(Layout.GetElevatorCell(Shafts[Index]));
		if (TestNotNull(TEXT("Cab spawned"), Cab))
		{
			TestTrue(TEXT("The cab stands at the door's layer, flush with its floor"), Cab->GetActorLocation().Equals(Floor, 1.0));
			const AActor* Ground = FindGround(World, Floor + FVector(0.0, 0.0, 50.0), 100.f, Player);
			TestTrue(FString::Printf(TEXT("The cab carries pawns (hit %s)"), *GetNameSafe(Ground)), Ground == Cab);
		}
	}
	TestTrue(TEXT("The player stands on the entrance cab"),
		FindGround(World, Player->GetActorLocation(), Player->GetDefaultHalfHeight() + 20.f, Player) == Builder->GetElevatorCabs()[0]);
	return true;
}

#endif
