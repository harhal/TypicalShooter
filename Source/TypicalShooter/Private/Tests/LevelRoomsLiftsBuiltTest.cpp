// Tests for the lifts the rooms builder puts in lift shafts (LevelStructures R2a): one per lift stairs on the server,
// standing on the lower floor with the shaft's openings, none on clients, gone on a rebuild.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelLift.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsLiftsBuiltTest
{
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Piece;
		Biome->Rooms.Ramp = Piece;
		Biome->Rooms.Wall = Piece;
		Biome->Rooms.Doorway = Piece;
		Biome->Rooms.Stripe = Piece;
		Biome->Rooms.DoorStripe = Piece;
		Biome->Rooms.Chamfer = Piece;
		return Biome;
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const ULevelBiome* Biome, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = 7;
		Builder->Rooms.LiftShare = 1.f;
		Builder->bGenerateOnBeginPlay = bGenerate;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsLiftsBuiltTest, "TypicalShooter.LevelRooms.LiftsBuilt",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsLiftsBuiltTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsLiftsBuiltTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, MakeBiome(), true);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelRoomGeometry& Geometry = Builder->GetGeometry();
	TArray<const FLevelDoor*> LiftDoors;
	for (const FLevelDoor& Door : Layout.Doors)
	{
		if (Door.bLift)
		{
			LiftDoors.Add(&Door);
		}
	}
	if (!TestTrue(TEXT("The level has lift stairs"), LiftDoors.Num() > 0)
		|| !TestEqual(TEXT("A lift per lift stairs"), Builder->GetLifts().Num(), LiftDoors.Num()))
	{
		return false;
	}
	for (int32 Index = 0; Index < LiftDoors.Num(); ++Index)
	{
		const FLevelDoor& Door = *LiftDoors[Index];
		const ALevelLift* Lift = Builder->GetLifts()[Index];
		const bool bUp = Door.Dir == ELevelCellDir::Up;
		const FLevelCell Lower = bUp ? Door.Cell : Door.GetOtherCell();
		const FLevelCell Upper = bUp ? Door.GetOtherCell() : Door.Cell;
		const FString Where = FString::Printf(TEXT("Lift %s"), *Lower.ToString());
		TestTrue(Where + TEXT(": on the lower floor"), Lift->GetActorLocation().Equals(Geometry.GetCellLocation(Lower), 1.f));
		TestEqual(Where + TEXT(": lower openings"), Lift->GetOpenMask(0), LevelRoomPieces::GetOpenFaces(Layout, Lower));
		TestEqual(Where + TEXT(": upper openings"), Lift->GetOpenMask(1), LevelRoomPieces::GetOpenFaces(Layout, Upper));
		TestNotEqual(Where + TEXT(": open on both floors"), Lift->GetOpenMask(0) * Lift->GetOpenMask(1), 0);
		TestEqual(Where + TEXT(": rises a layer"), Lift->Rise, Geometry.LayerHeight);
		TestEqual(Where + TEXT(": fills the cell"), Lift->TileSize, Geometry.TileSize);
	}

	ALevelRoomsBuilder* Client = SpawnBuilder(*Fixture.World, nullptr, false);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	TestTrue(TEXT("Clients spawn no lifts (they are replicated)"), Client->GetLifts().IsEmpty());
	Client->Destroy();

	TWeakObjectPtr<ALevelLift> Old = Builder->GetLifts()[0];
	Builder->GenerateAndBuild(Layout.Seed + 1);
	TestFalse(TEXT("A rebuild removes the old lifts"), Old.IsValid());
	return true;
}

#endif
