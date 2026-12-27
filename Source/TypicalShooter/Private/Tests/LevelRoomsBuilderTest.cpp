// Tests for ALevelRoomsBuilder in a bare world: pieces and doors of the layout, players at the entrance elevator, the
// main exit elevator open from the start, rebuild through it, clients build the same pieces (LevelRooms R6, R19, R20).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelRoomsTestFixture.h"
#include "LevelBiomeTestFixture.h"
#include "EngineUtils.h"
#include "InteractionComponent.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelGenSettings.h"
#include "PuzzleSlotsTestDecor.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/DefaultPawn.h"
#include "GameFramework/PlayerController.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/LevelSeeds.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/Rooms/LevelDoor.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/LevelRoomPieces.h"
#include "LevelGen/Rooms/LevelElevatorCab.h"
#include "LevelGen/Rooms/LevelRoomShafts.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "Tests/TestEnemies.h"

namespace LevelRoomsBuilderTest
{
	ULevelBiome* MakeBiome()
	{
		return LevelBiomeTest::MakeBiome();
	}

	ALevelRoomsBuilder* SpawnBuilder(UWorld& World, const ULevelBiome* Biome, const int32 Seed, const bool bGenerate)
	{
		ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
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
	TestEqual(TEXT("A piece per layout piece (a prefab per layer of a chamfer, ChamferKinds R4), spawn tile, reward point tile and core (the shop tile)"), Builder->GetPieces().Num(),
		LevelRoomsTest::CountPrefabs(LevelRoomPieces::Collect(Layout)) + Builder->GetSpawnTileCells().Num() + Builder->GetRewardTileCells().Num() + Builder->GetCorePlacements().Num());
	TestTrue(TEXT("Pieces are tagged"), Builder->GetPieces()[0]->ActorHasTag(ULevelGenSettings::Get().PieceTag));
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

	// The entrance cab brings the player to the door (LevelGenerationRules A3): anywhere in the shaft while it rides.
	TestTrue(TEXT("The player stands in the entrance elevator"),
		Layout.Blocks[Layout.Entrance].Cells.Contains(Builder->GetGeometry().FindCell(Player->GetActorLocation())));
	if (!TestEqual(TEXT("Exits: the main elevator, then the bonus ones"), Builder->GetExits().Num(), 1 + Layout.BonusElevators.Num()))
	{
		return false;
	}
	ALevelExit* Exit = Builder->GetExits()[0];
	TestFalse(TEXT("The main exit waits for the key card (BossArena R12)"), Exit->IsOpen());
	TestEqual(TEXT("It stands in the main exit elevator"), Builder->GetGeometry().FindCell(Exit->GetActorLocation()),
		Layout.GetElevatorCell(Layout.MainExit));

	// A client builds the same pieces from the replicated info.
	ALevelRoomsBuilder* Client = SpawnBuilder(World, nullptr, 0, false);
	Client->ApplyBuildInfo(Builder->GetBuildInfo());
	TestEqual(TEXT("Client builds the same pieces"), Client->GetPieces().Num(), Builder->GetPieces().Num());
	TestTrue(TEXT("Client spawns no doors"), Client->GetDoors().IsEmpty());
	Client->Destroy();
	const int32 FirstSeed = Layout.Seed;
	TWeakObjectPtr<AActor> OldPiece = Builder->GetPieces()[0];
	// The exit's cab leaves with every player only (LevelGenerationRules A4c).
	Player->TeleportTo(Builder->GetElevatorCabs()[1]->GetActorLocation() + FVector(0.0, 0.0, Player->GetDefaultHalfHeight() + 5.0), FRotator::ZeroRotator);
	LevelParamsTest::TakeKeyCard(*Builder);
	IPlayerInteractive::Execute_Interact(Exit, EInteractionType::Open);
	Fixture.Tick(0.05f + Builder->GetElevatorCabs()[1]->GetRideDuration() + 0.1f); // the exit cab leaves first
	TestEqual(TEXT("Next level"), Builder->GetLevelNumber(), 1);
	TestEqual(TEXT("Seed = hash(run seed, level, exit)"), Builder->GetLayout().Seed, LevelSeeds::MakeLevelSeed(7, 1, 0));
	TestNotEqual(TEXT("A new layout"), Builder->GetLayout().Seed, FirstSeed);
	TestFalse(TEXT("Old pieces are gone"), OldPiece.IsValid());
	// The level was built around the exit cab (LevelGenerationRules A4a); the floating test pawn did not ride its platform.
	TestEqual(TEXT("The player is in the new entrance shaft"), Builder->GetGeometry().FindCell(Player->GetActorLocation()).Hex,
		Builder->GetLayout().GetElevatorCell(Builder->GetLayout().Entrance).Hex);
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
	Builder->Rooms.Power = LevelRoomsTest::MakeFixedPower();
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
	TestFalse(TEXT("Sealed until powered"), Door->GetStates()->IsPowered() || Door->IsOpen());

	// The player brings the resource from the loot or the shop (BiomeSettings R15): no keys lie in corridors.
	for (TActorIterator<AItemsContainer> It(Fixture.World); It; ++It)
	{
		const int32 Block = Layout.GetBlockAt(Builder->GetGeometry().FindCell(It->GetActorLocation()));
		TestTrue(TEXT("Only mechanisms are containers in corridors"),
			It->IsA<ALevelMechanism>() || (Layout.Blocks.IsValidIndex(Block) && !Layout.Blocks[Block].IsCorridor()));
	}
	Actor->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("The soul powers the mechanism"), Actor->IsPowering());
	TestTrue(TEXT("The mechanism powers its door"), Door->GetStates()->IsPowered());
	Actor->InventoryComponent->RemoveItem(FHhAxialCoord(0, 0));
	TestFalse(TEXT("Without the soul the door awaits power again (TileStates R9)"), Door->GetStates()->IsPowered());

	for (int32 Index = 0; Index < Layout.Doors.Num(); ++Index)
	{
		if (Layout.Doors[Index].State == ELevelDoorState::Broken)
		{
			TestFalse(TEXT("Broken doors stay closed"), Builder->GetDoors()[Index]->IsOpen());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsRewardRoomTest, "TypicalShooter.LevelRooms.RewardRoom",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsRewardRoomTest::RunTest(const FString& Parameters)
{
	using namespace LevelRoomsBuilderTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ULevelBiome* Biome = MakeBiome();
	LevelBiomeTest::SetOneEnemyEncounter(*Biome, ATestEnemy::StaticClass());
	PuzzleSlotsTestDecor::AddSlotDecor(*Biome); // the puzzle needs slots (LevelGenerationRules B8)
	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(World);
	Builder->Biome = Biome;
	Builder->bGenerateOnBeginPlay = false;
	Builder->Rooms.BigArenaBonuses = Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(0.f);
	Builder->Rooms.RewardRoomCount = {8, 8};
	Builder->Rooms.SideRewardRoomShare = 0.f; // reward rooms at arenas first
	Builder->Rooms.BonusElevatorCount = {0, 0};
	Builder->Rooms.Puzzles.RewardRoom.Kinds = {{EArenaPuzzleKind::PressButton, 1.f}};
	Builder->Rooms.Power = LevelRoomsTest::MakeFixedPower(); // every reward room behind a puzzle
	Builder->Rooms.Puzzles.RewardRoom.WaveChance = Builder->Rooms.Puzzles.RewardRoom.BossChance = 0.f;
	Builder->FinishSpawning(FTransform::Identity);
	Builder->GenerateAndBuild(3);
	const FLevelRoomLayout& Layout = Builder->GetLayout();

	const int32 ArenaBlocks = Layout.Blocks.FilterByPredicate([](const FLevelBlock& Block) { return Block.IsArena(); }).Num();
	TestEqual(TEXT("An arena actor per arena block"), Builder->GetArenas().Num(), ArenaBlocks);
	const int32 RewardRoom = Layout.Blocks.IndexOfByPredicate([](const FLevelBlock& Block) { return Block.Kind == ELevelRoomKind::RewardRoom; });
	if (!TestNotEqual(TEXT("A reward room"), RewardRoom, int32(INDEX_NONE)))
	{
		return false;
	}
	const int32 ArenaBlock = Layout.Blocks[RewardRoom].Owner;
	ALevelArena* Arena = *Builder->GetArenas().FindByPredicate([&](const ALevelArena* Item) { return Item->Cells == Layout.Blocks[ArenaBlock].Cells; });
	const int32 RewardRoomWallIndex = Layout.FindDoor(RewardRoom, ArenaBlock);
	ALevelDoor* RewardRoomWall = Builder->GetDoors()[RewardRoomWallIndex];
	TestEqual(TEXT("The reward room wall is a reward room wall"), RewardRoomWall->GetState(), ELevelDoorState::RewardRoomWall);
	TestFalse(TEXT("The arena does not open it: its puzzle does (ArenaPuzzles R9)"), Arena->RewardRoomWalls.Contains(RewardRoomWall));
	TestEqual(TEXT("The arena locks its arena doors"), Arena->Doors.Num(),
		Layout.GetDoorsOf(ArenaBlock).FilterByPredicate([&](int32 Door) { return Layout.Doors[Door].State == ELevelDoorState::Arena; }).Num());
	const int32 RewardCount = Layout.Rewards.FilterByPredicate([&](const FLevelRewardSpot& Reward)
	{
		return Reward.Block == ArenaBlock && (Reward.Kind == ELevelRewardKind::Base || Reward.Kind == ELevelRewardKind::RewardRoom);
	}).Num();
	TestEqual(TEXT("The arena carries its base and reward room rewards"), Arena->Rewards.Num(), RewardCount);
	TestEqual(TEXT("Waves from the biome's pool"), Arena->Waves.Num(), 1);

	APawn* Player = World.SpawnActor<ADefaultPawn>(Builder->GetGeometry().GetCellLocation(Layout.Blocks[ArenaBlock].Cells[0]) + FVector(0.f, 0.f, 90.f), FRotator::ZeroRotator);
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Entering starts the fight"), Arena->IsFighting());
	TestFalse(TEXT("The reward room wall stays shut"), RewardRoomWall->IsOpen());
	Fixture.Tick(2.f);
	for (TActorIterator<AEnemyCharacter> It(&World); It; ++It)
	{
		It->Destroy();
	}
	Fixture.Tick(0.5f);
	TestTrue(TEXT("Cleared"), Arena->IsCleared());
	TestFalse(TEXT("Clearing alone leaves the reward room wall shut"), RewardRoomWall->GetStates()->IsPowered());
	const int32 PuzzleIndex = Layout.Puzzles.IndexOfByPredicate([&](const FLevelArenaPuzzle& Puzzle)
	{
		return Layout.Rewards.IsValidIndex(Puzzle.Reward) && Layout.GetBlockAt(Layout.Rewards[Puzzle.Reward].Cell) == RewardRoom;
	});
	if (TestTrue(TEXT("The reward room has a puzzle"), Builder->GetPuzzles().IsValidIndex(PuzzleIndex) && IsValid(Builder->GetPuzzles()[PuzzleIndex])))
	{
		for (AArenaPuzzleTrigger* Button : Builder->GetPuzzles()[PuzzleIndex]->Triggers)
		{
			IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
		}
	}
	Fixture.Tick(1.f);
	TestTrue(TEXT("Its puzzle solved: the reward room wall opens"), RewardRoomWall->IsOpen());
	const FLevelCell RewardRoomCell = Layout.Blocks[RewardRoom].Cells[0];
	TestTrue(TEXT("A reward waits in the reward room"), Arena->GetRewardContainers().ContainsByPredicate([&](const AItemsContainer* Container)
	{
		return Builder->GetGeometry().FindCell(Container->GetActorLocation()) == RewardRoomCell;
	}));
	Player->Destroy();
	return true;
}

// The boss arrives in the elevator's cab and blocks its departure (LevelGenerationRules A3a).
#endif
