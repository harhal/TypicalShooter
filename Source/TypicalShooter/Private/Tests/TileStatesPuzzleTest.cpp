// Tests for puzzles as power sources (TileStates R8-R10): triggers await the cleared arena and power when counted, a fight
// seals them, the solved puzzle powers its targets for good, whatever they are.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "EngineUtils.h"
#include "InventoryComponent.h"
#include "ItemsContainer.h"
#include "ShootingTestFixture.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/Rooms/LevelArena.h"
#include "LevelGen/Rooms/LevelBonusElevator.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/States/LevelPowerBeam.h"
#include "LevelGen/States/LevelPowerLinksComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "PowerGrid/PowerSourceItems.h"
#include "TileStatesTestActors.h"

namespace TileStatesPuzzleTest
{
	struct FSetup
	{
		ShootingTest::FWorldFixture Fixture{true};
		ALevelArena* Arena = nullptr;
		AArenaPuzzle* Puzzle = nullptr;
		ATileStatesTestObject* Target = nullptr;

		explicit FSetup(const bool bCorridor)
		{
			const FLevelRoomGeometry Geometry{800.f, 600.f};
			const FTransform At(Geometry.GetCellLocation(FLevelCell(0, 0, 0)));
			Arena = Fixture.World->SpawnActorDeferred<ALevelArena>(ALevelArena::StaticClass(), At);
			Arena->Cells = {FLevelCell(0, 0, 0)};
			Arena->Geometry = Geometry;
			Arena->SpawnPoints = {At};
			Arena->FirstWaveDelay = 0.1f;
			Arena->bOnlyFollowUps = bCorridor;
			Arena->FinishSpawning(At);
			Target = Fixture.World->SpawnActor<ATileStatesTestObject>();
			Target->State->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
		}

		void SpawnPuzzle(const EArenaPuzzleKind Kind, TFunctionRef<void(AArenaPuzzle&)> Configure)
		{
			Puzzle = Fixture.World->SpawnActorDeferred<AArenaPuzzle>(AArenaPuzzle::StaticClass(), FTransform::Identity);
			Puzzle->Spec.Kind = Kind;
			Puzzle->Arena = Arena;
			Configure(*Puzzle);
			Puzzle->FinishSpawning(FTransform::Identity);
			Target->State->AddSource(Puzzle->GetStates());
		}

		TArray<TObjectPtr<AArenaPuzzleTrigger>> SpawnButtons(const int32 Count) const
		{
			TArray<TObjectPtr<AArenaPuzzleTrigger>> Buttons;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Buttons.Add(Fixture.World->SpawnActor<AArenaButtonTrigger>(FVector(100.f * Index, 300.f, 0.f), FRotator::ZeroRotator));
			}
			return Buttons;
		}

		void StartFight() const
		{
			FEnemyWave Wave;
			Wave.Enemies.Add({AEnemyCharacter::StaticClass(), 1});
			Arena->StartFight({Wave});
		}

		void WinFight() const
		{
			Fixture.Tick(0.5f);
			for (TActorIterator<AEnemyCharacter> It(Fixture.World); It; ++It)
			{
				It->Destroy();
			}
			Fixture.Tick(0.5f);
		}

		static void Press(AActor* Button) { IPlayerInteractive::Execute_Interact(Button, EInteractionType::Press); }
		static FString NameOf(AActor* Button) { return IPlayerInteractive::Execute_GetInteractionName(Button).ToString(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesPuzzleTriggersTest, "TypicalShooter.TileStates.Puzzle.Triggers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesPuzzleTriggersTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesPuzzleTest;
	FSetup Setup(false);
	const TArray<TObjectPtr<AArenaPuzzleTrigger>> Buttons = Setup.SpawnButtons(2);
	Setup.SpawnPuzzle(EArenaPuzzleKind::PressAllButtons, [&](AArenaPuzzle& Puzzle) { Puzzle.Triggers = Buttons; });
	ULevelStateComponent* Button = Buttons[0]->GetStates();

	TestEqual(TEXT("Not cleared: the trigger awaits power"), Button->GetState(), ETileState::AwaitingPower);
	TestTrue(TEXT("Its name says so"), FSetup::NameOf(Buttons[0]).Contains(TEXT("no power")));
	FSetup::Press(Buttons[0]);
	TestFalse(TEXT("Pressing does nothing"), Button->IsPowering());

	Setup.StartFight();
	TestEqual(TEXT("A fight seals it"), Button->GetState(), ETileState::Sealed);
	Setup.WinFight();
	TestTrue(TEXT("The cleared arena powers for good"), Setup.Arena->GetClearedPower()->IsPowering());
	TestEqual(TEXT("Cleared: ready"), Button->GetState(), ETileState::Ready);
	FSetup::Press(Buttons[0]);
	TestTrue(TEXT("Counted = powering"), Button->IsPowering() && Buttons[0]->IsCounted());
	TestFalse(TEXT("One of two: the target has no power"), Setup.Target->State->CanUse());

	Setup.StartFight();
	FSetup::Press(Buttons[1]);
	TestFalse(TEXT("Sealed by another fight: not counted"), Buttons[1]->IsCounted());
	TestTrue(TEXT("The counted one keeps powering"), Button->IsPowering());
	Setup.WinFight();
	FSetup::Press(Buttons[1]);
	TestTrue(TEXT("Solved: the puzzle powers"), Setup.Puzzle->IsSolved() && Setup.Puzzle->GetStates()->IsPowering());
	TestTrue(TEXT("The target is ready"), Setup.Target->State->CanUse());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesPuzzleMechanismsTest, "TypicalShooter.TileStates.Puzzle.Mechanisms",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesPuzzleMechanismsTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesPuzzleTest;
	FSetup Setup(true);
	ALevelMechanism* Mechanism = Setup.Fixture.World->SpawnActor<ALevelMechanism>(FVector(0.f, -300.f, 0.f), FRotator::ZeroRotator);
	USceneComponent* Root = NewObject<USceneComponent>(Setup.Target);
	Setup.Target->SetRootComponent(Root);
	Root->RegisterComponent();
	Setup.Target->SetActorLocation(FVector(600.f, 0.f, 0.f));
	Setup.SpawnPuzzle(EArenaPuzzleKind::PowerMechanisms, [&](AArenaPuzzle& Puzzle) { Puzzle.Mechanisms = {Mechanism}; });

	ULevelPowerLinksComponent* Links = NewObject<ULevelPowerLinksComponent>(Setup.Arena);
	Links->RegisterComponent();
	Links->ShowLinksOf(Mechanism);
	TestTrue(TEXT("The laser goes past the puzzle to what it opens"), Links->GetBeams().Num() == 1
		&& Links->GetBeams()[0]->GetEnd().Equals(Setup.Target->State->GetLinkPoint()));

	Mechanism->InventoryComponent->AddItem(PowerSourceItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("Corridor puzzle: solved at once"), Setup.Target->State->CanUse());
	Mechanism->InventoryComponent->RemoveItem(FHhAxialCoord(0, 0));
	TestFalse(TEXT("The soul taken back"), Mechanism->IsPowering());
	TestTrue(TEXT("A solved puzzle powers for good"), Setup.Target->State->CanUse());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesPuzzleTargetsTest, "TypicalShooter.TileStates.Puzzle.Targets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesPuzzleTargetsTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesPuzzleTest;
	FSetup Setup(true);
	const TArray<TObjectPtr<AArenaPuzzleTrigger>> Buttons = Setup.SpawnButtons(1);
	TestEqual(TEXT("A trigger without a puzzle needs no power"), Buttons[0]->GetStates()->GetState(), ETileState::Ready);
	Setup.SpawnPuzzle(EArenaPuzzleKind::PressButton, [&](AArenaPuzzle& Puzzle) { Puzzle.Triggers = Buttons; });
	ALevelBonusElevator* Elevator = Setup.Fixture.World->SpawnActor<ALevelBonusElevator>();
	TestEqual(TEXT("The elevator awaits power"), Elevator->GetStates()->GetState(), ETileState::AwaitingPower);
	Elevator->GetStates()->AddSource(Setup.Puzzle->GetStates());
	TestEqual(TEXT("and waits"), Elevator->GetState(), ELevelBonusElevatorState::Waiting);
	FSetup::Press(Buttons[0]);
	TestEqual(TEXT("Solved: the elevator is called"), Elevator->GetState(), ELevelBonusElevatorState::Arriving);
	return true;
}

#endif
