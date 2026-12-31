// Play In Editor check of the HUD interaction list (Docs/Features/Interaction.md, R5-R7): BP_InteractionHint (a
// UInteractionListWidget in BP_HUD) shows nothing without targets, puts the selected target with its key hint in the
// fixed slot, shifts rows when the selection moves and hides everything while the inventory is open.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/InteractionListTestState.h"
#include "Tests/InputTestKeys.h"
#include "Tests/TestMaps.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionListWidgetTest, "TypicalShooter.Interaction.ListWidget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInteractionListWidgetTest::RunTest(const FString& Parameters)
{
	using FListState = InteractionListTest::FListState;
	const TSharedRef<FListState> State = MakeShared<FListState>();

	auto Step = [State](TFunction<void()> Fn, const float Delay = 0.3f)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([State, Fn = MoveTemp(Fn)]()
		{
			if (State->bReady)
			{
				Fn();
			}
		}, Delay));
	};
	auto Tap = [&Step, State](const FKey Key)
	{
		Step([State, Key]() { State->SendKey(Key, IE_Pressed); }, 0.0f);
		Step([State, Key]() { State->SendKey(Key, IE_Released); }, 0.1f);
	};

	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		State->WaitStarted = State->WaitStarted == 0.0 ? FPlatformTime::Seconds() : State->WaitStarted;
		if (State->TryResolve())
		{
			State->bReady = true;
			return true;
		}
		if (FPlatformTime::Seconds() - State->WaitStarted > 15.0)
		{
			AddError(TEXT("PIE did not provide the player, a UInteractionListWidget with rows in the HUD and two AItemsContainer within 15 s."));
			return true;
		}
		return false;
	}));

	// No targets in reach: nothing shown.
	Step([State]()
	{
		State->FirstLocation = State->First->GetActorLocation();
		State->SecondLocation = State->Second->GetActorLocation();
		State->First->SetActorLocation(State->FirstLocation + FVector(20000.f, 0.f, 0.f));
		State->Second->SetActorLocation(State->SecondLocation + FVector(20000.f, 0.f, 0.f));
		State->First->DisplayName = FText::FromString(TEXT("Alpha"));
		State->Second->DisplayName = FText::FromString(TEXT("Beta"));
	}, 0.5f);
	Step([this, State]()
	{
		TestEqual(TEXT("Five rows"), State->Rows().Num(), 5);
		TestEqual(TEXT("Nothing shown without targets"), State->Rows(), TArray<FString>{TEXT("-"), TEXT("-"), TEXT("-"), TEXT("-"), TEXT("-")});
	}, 0.5f);

	// Two containers in reach: the selected one in the middle row with the key hint, the other below it.
	Step([State]()
	{
		State->First->SetActorLocation(State->FirstLocation);
		State->Second->SetActorLocation(State->FirstLocation + FVector(0.f, 80.f, 0.f));
		APawn* Pawn = State->Controller->GetPawn();
		Pawn->TeleportTo(State->FirstLocation + FVector(-60.f, 40.f, 50.f), Pawn->GetActorRotation());
	}, 0.0f);
	Step([this, State]()
	{
		const FString A = State->CandidateName(0);
		const FString B = State->CandidateName(1);
		TestEqual(TEXT("Selected in the fixed row, next below"), State->Rows(), TArray<FString>{TEXT("-"), TEXT("-"), A + TEXT("*"), B, TEXT("-")});
	}, 0.5f);

	// Selecting the next target shifts the rows up.
	Step([State]() { State->StepSelection(1); }, 0.0f);
	Step([this, State]()
	{
		const FString A = State->CandidateName(0);
		const FString B = State->CandidateName(1);
		TestEqual(TEXT("Rows shift, selection stays in the fixed row"), State->Rows(), TArray<FString>{TEXT("-"), A, B + TEXT("*"), TEXT("-"), TEXT("-")});
		TestTrue(TEXT("The selected target is outlined"), State->IsHighlighted(1));
		TestFalse(TEXT("The previous target is not outlined"), State->IsHighlighted(0));
	});

	// Inventory open: hidden, no outline.
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));
	Step([this, State]()
	{
		TestEqual(TEXT("Hidden while the inventory is open"), State->Rows(), TArray<FString>{TEXT("-"), TEXT("-"), TEXT("-"), TEXT("-"), TEXT("-")});
		TestFalse(TEXT("No outline while the inventory is open"), State->IsHighlighted(0) || State->IsHighlighted(1));
	});
	Tap(InputTestKeys::Keyboard(TEXT("IA_ToggleInventory")));

	Step([State]()
	{
		State->Second->SetActorLocation(State->SecondLocation);
		State->First->DisplayName = FText::GetEmpty();
		State->Second->DisplayName = FText::GetEmpty();
	}, 0.0f);
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
