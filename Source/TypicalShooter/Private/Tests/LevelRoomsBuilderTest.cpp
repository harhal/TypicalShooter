// Tests for ALevelRoomsBuilder in a bare world: pieces and doors of the layout, players at the entrance elevator, the
// main exit elevator open from the start, rebuild through it, clients build the same pieces (LevelRooms R6, R19, R20).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemsContainer.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelBuilder.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"

namespace LevelRoomsBuilderTest
{
	ULevelBiome* MakeBiome()
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Piece;
		Biome->Rooms.Ramp = Piece;
		Biome->Rooms.Wall = Piece;
		Biome->Rooms.Doorway = Piece;
		return Biome;
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const ULevelBiome* Biome, const int32 Seed, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->Seed = Seed;
		Builder->bGenerateOnBeginPlay = bGenerate;
		Builder->FinishSpawning(FTransform::Identity);
		return Builder;
	}

	int32 CountHorizontalDoors(const FLevelRoomLayout& Layout)
	{
		return Layout.Doors.FilterByPredicate([](const FLevelDoor& Door) { return !LevelCells::IsVertical(Door.Dir); }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsElevatorsTest, "TypicalShooter.LevelRooms.Elevators",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsElevatorsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsBuilderTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	APlayerController* Controller = World.SpawnActor<APlayerController>();
	APawn* Player = World.SpawnActor<ADefaultPawn>(FVector(0.f, 0.f, 5000.f), FRotator::ZeroRotator);
	Controller->Possess(Player);

	const ULevelBiome* Biome = MakeBiome();
	ALevelRoomsBuilder* Builder = SpawnBuilder(World, Biome, 7, true);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	if (!TestTrue(TEXT("Built"), Layout.Blocks.Num() > 0))
	{
		return false;
	}
	TestEqual(TEXT("A piece per layout piece"), Builder->GetPieces().Num(), LevelRoomPieces::Collect(Layout).Num());
	TestTrue(TEXT("Pieces are tagged"), Builder->GetPieces()[0]->ActorHasTag(ALevelRoomsBuilder::PieceTag));
	TestEqual(TEXT("A door slot per layout door"), Builder->GetDoors().Num(), Layout.Doors.Num());
	int32 DoorActors = 0;
	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		if (const ALevelDoor* Door = Builder->GetDoors()[Index])
		{
			++DoorActors;
			TestEqual(TEXT("Door in its state"), Door->GetState(), Layout.Doors[Index].State);
		}
	}
	TestEqual(TEXT("A door actor per door except stairs"), DoorActors, CountHorizontalDoors(Layout));

	const FLevelCell Entrance = Layout.Blocks[Layout.Entrance].Cells[0];
	TestEqual(TEXT("The player stands in the entrance elevator"), Builder->GetGeometry().FindCell(Player->GetActorLocation()), Entrance);
	if (!TestEqual(TEXT("One exit: the main elevator"), Builder->GetExits().Num(), 1))
	{
		return false;
	}
	ALevelExit* Exit = Builder->GetExits()[0];
	TestTrue(TEXT("The main exit is open from the start"), Exit->IsOpen());
	TestEqual(TEXT("It stands in the main exit elevator"), Builder->GetGeometry().FindCell(Exit->GetActorLocation()),
		Layout.Blocks[Layout.MainExit].Cells[0]);

	// A client builds the same pieces from the replicated info.
	ALevelRoomsBuilder* Client = SpawnBuilder(World, nullptr, 0, false);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	TestEqual(TEXT("Client builds the same pieces"), Client->GetPieces().Num(), Builder->GetPieces().Num());
	TestTrue(TEXT("Client spawns no doors"), Client->GetDoors().IsEmpty());
	Client->Destroy();

	const int32 FirstSeed = Layout.Seed;
	TWeakObjectPtr<AActor> OldPiece = Builder->GetPieces()[0];
	IPlayerInteractive::Execute_Interact(Exit, EInteractionType::Open);
	Fixture.Tick(0.05f);
	TestEqual(TEXT("Next level"), Builder->GetLevelNumber(), 1);
	TestEqual(TEXT("Seed = hash(run seed, level, exit)"), Builder->GetLayout().Seed, ALevelBuilder::MakeLevelSeed(7, 1, 0));
	TestNotEqual(TEXT("A new layout"), Builder->GetLayout().Seed, FirstSeed);
	TestFalse(TEXT("Old pieces are gone"), OldPiece.IsValid());
	TestEqual(TEXT("The player stands in the new entrance"), Builder->GetGeometry().FindCell(Player->GetActorLocation()),
		Builder->GetLayout().Blocks[Builder->GetLayout().Entrance].Cells[0]);
	TestTrue(TEXT("The same pawn"), Controller->GetPawn() == Player);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsLockedDoorsTest, "TypicalShooter.LevelRooms.LockedDoors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsLockedDoorsTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsBuilderTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World, MakeBiome(), 0, false);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	// A level with a mechanism door.
	int32 Spot = INDEX_NONE;
	for (int32 Seed = 1; Seed <= 20 && Spot == INDEX_NONE; ++Seed)
	{
		Builder->GenerateAndBuild(Seed);
		Spot = Layout.Mechanisms.IndexOfByPredicate([](const FLevelMechanismSpot& Item) { return Item.Door != INDEX_NONE; });
	}
	if (!TestNotEqual(TEXT("Some level has a mechanism door"), Spot, int32(INDEX_NONE)))
	{
		return false;
	}
	TestEqual(TEXT("A mechanism per spot"), Builder->GetMechanisms().Num(), Layout.Mechanisms.Num());
	const FLevelMechanismSpot& Mechanism = Layout.Mechanisms[Spot];
	ALevelMechanism* Actor = Builder->GetMechanisms()[Spot];
	ALevelDoor* Door = Builder->GetDoors()[Mechanism.Door];
	TestTrue(TEXT("The mechanism stands on its cell"), Builder->GetGeometry().FindCell(Actor->GetActorLocation()) == Mechanism.Cell);
	TestEqual(TEXT("Its door is a mechanism door"), Door->GetState(), ELevelDoorState::Mechanism);
	TestFalse(TEXT("Sealed until powered"), Door->IsUnsealed() || Door->IsOpen());

	AItemsContainer* Key = Builder->GetKeyContainers()[Spot];
	if (!TestNotNull(TEXT("A key container"), Key))
	{
		return false;
	}
	TestTrue(TEXT("The key lies in the key block"), Layout.GetBlockAt(Builder->GetGeometry().FindCell(Key->GetActorLocation())) == Mechanism.KeyBlock);
	const TArray<TPair<UInventoryItem*, FHhAxialCoord>> Keys = Key->InventoryComponent->GetPlacedItems();
	if (!TestEqual(TEXT("One soul inside"), Keys.Num(), 1))
	{
		return false;
	}
	Key->InventoryComponent->TransferItemToFreeLocation(Keys[0].Key, Actor->InventoryComponent);
	TestTrue(TEXT("The soul powers the mechanism"), Actor->IsActive());
	TestTrue(TEXT("The mechanism unseals its door"), Door->IsUnsealed());

	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		if (Layout.Doors[Index].State == ELevelDoorState::Broken)
		{
			TestFalse(TEXT("Broken doors stay closed"), Builder->GetDoors()[Index]->IsOpen());
		}
	}
	return true;
}

#endif
