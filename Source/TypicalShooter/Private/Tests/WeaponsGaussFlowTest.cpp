// The design's example in Play In Editor (ItemUpgrades, "Пример"): the gauss with a power cell, a radiator and rockets around
// it explodes; without the power cell it pierces again.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Tests/WeaponExampleFlow.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWeaponsGaussFlowTest, "TypicalShooter.Weapons.GaussFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWeaponsGaussFlowTest::RunTest(const FString& Parameters)
{
	using namespace WeaponExampleFlow;
	const TSharedRef<FState> State = MakeShared<FState>();
	const auto Step = [State](TFunction<void()> Fn, const float Delay) { WeaponExampleFlow::Step(State, MoveTemp(Fn), Delay); };
	Start(*this, State);

	// 1. The whole example: the explosion reaches the neighbour, nothing flies on.
	Step([this, State]()
	{
		TestNotNull(TEXT("The gauss lies in the slot"), State->Put(TEXT("Gauss"), State->Slot));
		State->Cell = State->Put(TEXT("PowerCell"), HexFaces::GetNeighbor(State->Slot, EHexFace::TopLeft));
		State->Put(TEXT("Radiator"), HexFaces::GetNeighbor(State->Slot, EHexFace::BottomLeft));
		State->Put(TEXT("Rockets"), HexFaces::GetNeighbor(State->Slot, EHexFace::Right));
	}, 0.3f);
	Fire(State);
	Step([this, State]()
	{
		if (FApp::CanEverRender())
		{
			FScreenshotRequest::RequestScreenshot(TEXT("WeaponsGaussFlow_Hit"), true, false);
		}
		TestTrue(TEXT("The shot hits"), State->Target->GetTotalDamageTaken() > 0.f);
		State->SavedBeside = State->Beside->GetTotalDamageTaken();
		State->SavedBehind = State->Behind->GetTotalDamageTaken();
		TestTrue(TEXT("The rockets explode"), State->SavedBeside > 0.f);
		TestEqual(TEXT("... and the shot does not pierce"), State->SavedBehind, 0.f);
		if (State->Cell.IsValid())
		{
			State->Inventory->DestroyItem(State->Cell.Get());
		}
	}, 0.6f);

	// 2. Without the power cell the rockets do nothing: the gauss pierces.
	Fire(State);
	Step([this, State]()
	{
		TestEqual(TEXT("No explosion without the power cell"), State->Beside->GetTotalDamageTaken(), State->SavedBeside);
		TestTrue(TEXT("... the shot goes through the target"), State->Behind->GetTotalDamageTaken() > State->SavedBehind);
	}, 0.6f);

	Finish();
	return true;
}

#endif
