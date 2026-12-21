// Play In Editor check of the interaction list slide (Docs/Features/Interaction.md, R6): after the selection moves the
// rows start shifted by the step and slide back to rest within ScrollAnimTime; with ScrollAnimTime 0 they jump at once.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/InteractionListTestState.h"
#include "Tests/TestMaps.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionListScrollTest, "TypicalShooter.Interaction.ListScroll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FInteractionListScrollTest::RunTest(const FString& Parameters)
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

	Step([State]()
	{
		State->List->ScrollAnimTime = 0.5f;
		State->PlaceTwoContainersInReach();
	}, 0.5f);
	Step([this, State]() { TestEqual(TEXT("At rest before stepping"), State->List->GetScrollOffset(), 0.f); }, 0.5f);

	// Selecting the next target (down the list): rows start one row lower and slide up.
	Step([State]() { State->SendKey(EKeys::Gamepad_DPad_Down, IE_Pressed); }, 0.0f);
	Step([State]() { State->SendKey(EKeys::Gamepad_DPad_Down, IE_Released); }, 0.1f);
	Step([this, State]()
	{
		const float Offset = State->List->GetScrollOffset();
		TestTrue(FString::Printf(TEXT("Rows still sliding shortly after the step (offset %.2f)"), Offset), Offset > 0.05f && Offset < 1.f);
	}, 0.0f);
	Step([this, State]() { TestEqual(TEXT("Rows at rest after ScrollAnimTime"), State->List->GetScrollOffset(), 0.f); }, 0.6f);

	// Back up the list: the slide goes the other way.
	Step([State]() { State->SendKey(EKeys::Gamepad_DPad_Up, IE_Pressed); }, 0.0f);
	Step([State]() { State->SendKey(EKeys::Gamepad_DPad_Up, IE_Released); }, 0.1f);
	Step([this, State]()
	{
		const float Offset = State->List->GetScrollOffset();
		TestTrue(FString::Printf(TEXT("Stepping up slides the other way (offset %.2f)"), Offset), Offset < -0.05f && Offset > -1.f);
	}, 0.0f);

	// ScrollAnimTime 0: no slide.
	Step([State]() { State->List->ScrollAnimTime = 0.f; }, 0.6f);
	Step([State]() { State->SendKey(EKeys::Gamepad_DPad_Down, IE_Pressed); }, 0.0f);
	Step([State]() { State->SendKey(EKeys::Gamepad_DPad_Down, IE_Released); }, 0.1f);
	Step([this, State]() { TestEqual(TEXT("Instant with ScrollAnimTime 0"), State->List->GetScrollOffset(), 0.f); }, 0.0f);

	Step([State]()
	{
		State->List->ScrollAnimTime = 0.12f;
		State->RestoreContainers();
	}, 0.0f);
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	return true;
}

#endif
