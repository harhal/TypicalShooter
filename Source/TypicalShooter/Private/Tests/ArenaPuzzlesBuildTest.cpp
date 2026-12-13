// Tests for the arena puzzles in the layered level builder (ArenaPuzzles R1, R2, R8, R9): a puzzle actor per layout
// puzzle with its triggers in its arena and lamps over its reward; the upgraded reward appears only once solved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "ItemsContainer.h"
#include "PuzzleSlotsTestDecor.h"
#include "ShootingTestFixture.h"
#include "Engine/StaticMeshActor.h"
#include "Enemies/EnemyCharacter.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"

namespace ArenaPuzzlesBuildTest
{
	ALevelRoomsBuilder* SpawnBuilder(UWorld& World)
	{
		ULevelBiome* Biome = NewObject<ULevelBiome>();
		const TSoftClassPtr<AActor> Piece(AStaticMeshActor::StaticClass());
		Biome->Rooms.Floor = Biome->Rooms.Ramp = Biome->Rooms.Wall = Biome->Rooms.Doorway = Piece;
		Biome->Rooms.Stripe = Biome->Rooms.DoorStripe = Biome->Rooms.Chamfer = Piece;
		FEnemyWave Wave;
		Wave.Enemies.Add({AEnemyCharacter::StaticClass(), 1});
		Biome->Rooms.ArenaWavePool = {{{Wave}}};
		PuzzleSlotsTestDecor::AddSlotDecor(*Biome);
		ALevelRoomsBuilder* Builder = World.SpawnActorDeferred<ALevelRoomsBuilder>(ALevelRoomsBuilder::StaticClass(), FTransform::Identity);
		Builder->Biome = Biome;
		Builder->bGenerateOnBeginPlay = false;
		Builder->Rooms.BigArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.SmallArenaBonuses = FLevelArenaBonusChances(1.f);
		Builder->Rooms.RewardRoomCount = {0, 0};
		Builder->Rooms.BonusElevatorCount = {0, 0};
		FArenaPuzzleChances& Chances = Builder->Rooms.Puzzles.UpgradedReward;
		Chances.Kinds = {{EArenaPuzzleKind::PressAllButtons, 1.f}};
		Chances.WaveChance = Chances.BossChance = 0.f;
		Builder->FinishSpawning(FTransform::Identity);
		Builder->GenerateAndBuild(4);
		return Builder;
	}

	void WinArena(const ShootingTest::FWorldFixture& Fixture, const ALevelRoomsBuilder& Builder, const ALevelArena& Arena)
	{
		APawn* Player = Fixture.World->SpawnActor<ADefaultPawn>(Builder.GetGeometry().GetCellLocation(Arena.Cells[0]) + FVector(0.f, 0.f, 90.f), FRotator::ZeroRotator);
		Fixture.Tick(0.5f);
		Fixture.Tick(2.f);
		for (TActorIterator<AEnemyCharacter> It(Fixture.World); It; ++It)
		{
			It->Destroy();
		}
		Fixture.Tick(0.5f);
		Player->Destroy();
	}

	bool HasContainerAt(const ALevelArena& Arena, const FLevelRoomGeometry& Geometry, const FLevelCell& Cell)
	{
		return Arena.GetRewardContainers().ContainsByPredicate([&](const AItemsContainer* Container)
		{
			return IsValid(Container) && Geometry.FindCell(Container->GetActorLocation()) == Cell;
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesBuildTest, "TypicalShooter.ArenaPuzzles.Build.UpgradedReward", ShootingTest::Flags)
bool FArenaPuzzlesBuildTest::RunTest(const FString& Parameters)
{
	using namespace ArenaPuzzlesBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelRoomsBuilder* Builder = SpawnBuilder(*Fixture.World);
	const FLevelRoomLayout& Layout = Builder->GetLayout();
	const FLevelRoomGeometry& Geometry = Builder->GetGeometry();
	if (!TestTrue(TEXT("Built with puzzles"), !Layout.Puzzles.IsEmpty()) || !TestEqual(TEXT("A puzzle actor per layout puzzle"), Builder->GetPuzzles().Num(), Layout.Puzzles.Num()))
	{
		return false;
	}
	for (int32 Index = 0; Index < Layout.Puzzles.Num(); ++Index)
	{
		const FLevelArenaPuzzle& Spot = Layout.Puzzles[Index];
		const AArenaPuzzle* Puzzle = Builder->GetPuzzles()[Index];
		if (!TestNotNull(TEXT("Puzzle actor"), Puzzle))
		{
			continue;
		}
		TestEqual(TEXT("The rolled number of triggers"), Puzzle->Triggers.Num(), Spot.Spec.TriggerCount);
		for (int32 Trigger = 0; Trigger < Puzzle->Triggers.Num(); ++Trigger)
		{
			TestTrue(TEXT("Buttons"), Puzzle->Triggers[Trigger]->IsA<AArenaButtonTrigger>());
			TestEqual(TEXT("In its arena"), Layout.GetBlockAt(Geometry.FindCell(Puzzle->Triggers[Trigger]->GetActorLocation() + FVector(0.f, 0.f, 1.f))),
				Spot.Block);
		}
		TestEqual(TEXT("Lamps over its reward cell"), Geometry.FindCell(Puzzle->GetActorLocation() - FVector(0.f, 0.f, 200.f)), Layout.Rewards[Spot.Reward].Cell);
		TestTrue(TEXT("Lamps up in the air"), Puzzle->GetActorLocation().Z > Geometry.GetCellLocation(Layout.Rewards[Spot.Reward].Cell).Z + 100.f);
		TestEqual(TEXT("A lamp per trigger"), Puzzle->GetLamps().Num(), Spot.Spec.TriggerCount);
	}

	AArenaPuzzle* Puzzle = Builder->GetPuzzles()[0];
	const FLevelRewardSpot& Reward = Layout.Rewards[Layout.Puzzles[0].Reward];
	ALevelArena* Arena = Puzzle->Arena;
	if (!TestNotNull(TEXT("Its arena"), Arena))
	{
		return false;
	}
	WinArena(Fixture, *Builder, *Arena);
	TestTrue(TEXT("Cleared"), Arena->IsCleared());
	TestFalse(TEXT("No upgraded reward for clearing alone"), HasContainerAt(*Arena, Geometry, Reward.Cell));
	for (AArenaPuzzleTrigger* Button : Puzzle->Triggers)
	{
		IPlayerInteractive::Execute_Interact(Button, EInteractionType::Open);
	}
	TestTrue(TEXT("Solved"), Puzzle->IsSolved());
	TestTrue(TEXT("Solved: the upgraded reward appears on its cell"), HasContainerAt(*Arena, Geometry, Reward.Cell));
	const TObjectPtr<AItemsContainer>* Container = Arena->GetRewardContainers().FindByPredicate([&](const AItemsContainer* Item)
	{
		return Geometry.FindCell(Item->GetActorLocation()) == Reward.Cell;
	});
	TestEqual(TEXT("Of the reward's quality"), Container ? (*Container)->LootRarity : -1, Reward.Quality);
	return true;
}

#endif
