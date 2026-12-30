// The double jump of the game on a client of a listen server in Play In Editor (ItemUpgrades R24, R26): the client predicts the jump
// in the air and the server agrees with it.

#include "Tests/MovementNetFixture.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementItemJumpFlowTest, "TypicalShooter.Movement.ItemJump.ClientDoubleJump",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMovementItemJumpFlowTest::RunTest(const FString& Parameters)
{
	using namespace MovementNetTest;
	struct FJumps
	{
		int32 Client = 0;
		int32 Server = 0;
		double Gap = 0.0;
	};
	const TSharedRef<FState> State = MakeShared<FState>();
	const TSharedRef<FJumps> Jumps = MakeShared<FJumps>();
	const auto Watch = [State, Jumps]()
	{
		Jumps->Client = FMath::Max(Jumps->Client, State->Client->JumpCurrentCount);
		Jumps->Server = FMath::Max(Jumps->Server, State->Server->JumpCurrentCount);
	};
	const auto Hold = [State, Watch]()
	{
		const FObjectProperty* Property = FindFProperty<FObjectProperty>(ATypicalShooterCharacter::StaticClass(), TEXT("JumpAction"));
		State->Hold(Cast<UInputAction>(Property->GetObjectPropertyValue_InContainer(State->Client.Get())));
		Watch();
	};

	Start(*this, State, [this, State]()
	{
		TestTrue(TEXT("The double jump lies in the slot"), State->Give(TEXT("DoubleJump"), ItemBuildTags::Item_Role_Jump));
	});
	For(State, 1.0, []() {}); // the item reaches the client
	For(State, 0.1, Hold);
	For(State, 0.2, Watch);
	For(State, 0.1, Hold);
	For(State, 0.15, Watch);
	For(State, 0.05, [State, Jumps, Watch]()
	{
		Watch();
		Jumps->Gap = FMath::Max(Jumps->Gap, State->GetGap());
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Jumps]()
	{
		TestEqual(TEXT("The client jumps twice"), Jumps->Client, 2);
		TestEqual(TEXT("... and so does the server"), Jumps->Server, 2);
		TestTrue(FString::Printf(TEXT("They agree where the character is (%.0f cm apart)"), Jumps->Gap), Jumps->Gap < 60.0);
		return true;
	}));
	Finish(State);
	return true;
}

#endif
