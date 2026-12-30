// The dodge of the game on a client of a listen server in Play In Editor (ItemUpgrades R24): it comes with its area, the client dashes
// at once and the server follows in the same direction; the slot heats.

#include "Tests/MovementNetFixture.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Input/GameInputDefinitions.h"
#include "ItemBuild/SlotHeatComponent.h"
#include "Tests/InputTestKeys.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMovementDodgeFlowTest, "TypicalShooter.Movement.Dodge.ClientDodges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMovementDodgeFlowTest::RunTest(const FString& Parameters)
{
	using namespace MovementNetTest;
	TestTrue(TEXT("The dodge has a key"), InputTestKeys::Keyboard(TEXT("IA_Dodge")).IsValid());
	TestTrue(TEXT("... and a gamepad button"), InputTestKeys::Gamepad(TEXT("IA_Dodge")).IsValid());

	const TSharedRef<FState> State = MakeShared<FState>();
	const TSharedRef<FVector> From = MakeShared<FVector>(FVector::ZeroVector);
	const auto Hold = [State]() { State->Hold(GameInput::LoadAction(EGameInputAction::Dodge)); };
	const auto GetMoved = [State, From]() { return State->Client->GetActorLocation() - *From; };

	Start(*this, State, [State, From]() { *From = State->Client->GetActorLocation(); });
	For(State, 0.1, Hold);
	For(State, 0.5, []() {});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, GetMoved]()
	{
		TestTrue(TEXT("No dodge while its area is closed"), GetMoved().Size2D() < 10.0);
		State->OpenSlot(ItemBuildTags::Item_Role_Dodge);
		return true;
	}));
	For(State, 1.0, []() {}); // the ability reaches the client
	// Back, so that the direction is not the one a server without the client's word would take.
	const auto GoBack = [State]() { State->Client->AddMovementInput(-State->Client->GetActorForwardVector()); };
	For(State, 0.05, [GoBack, Hold]() { GoBack(); Hold(); });
	For(State, 0.6, []() {});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State, GetMoved]()
	{
		const FVector Moved = GetMoved();
		TestTrue(FString::Printf(TEXT("The client dodges back (%s)"), *Moved.ToCompactString()),
			(Moved | -State->Client->GetActorForwardVector()) > 250.0);
		TestTrue(FString::Printf(TEXT("The server agrees (%.0f cm apart)"), State->GetGap()), State->GetGap() < 10.0);
		const int32 Slot = State->Server->FindComponentByClass<UItemBuildComponent>()->FindSlot(ItemBuildTags::Item_Role_Dodge);
		TestTrue(TEXT("The slot is hot on the server"), State->Server->FindComponentByClass<USlotHeatComponent>()->GetHeat(Slot) > 0.f);
		TestTrue(TEXT("... and on the client"), State->Client->FindComponentByClass<USlotHeatComponent>()->GetHeat(Slot) > 0.f);
		return true;
	}));
	Finish(State);
	return true;
}

#endif
