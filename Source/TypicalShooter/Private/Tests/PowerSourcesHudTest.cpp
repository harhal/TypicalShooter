// HUD of the power sources (power sources R13): the status of every source with charges (working / refilling with
// progress / waiting with what it lacks), the model component firing on changes, the presenter pushing into the view
// and the Slate rows (text, colour, a refill bar advancing on its own).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "PowerGrid/PowerSourcesStatusComponent.h"
#include "Tests/PowerSourcesTestFixture.h"
#include "TypicalShooterCharacter.h"
#include "UI/CombatHud/PowerSources_Presenter.h"
#include "UI/Slate/PowerSourceList.h"
#include "UI/Style/HudColors.h"
#include "UI/Style/HudStyle.h"

namespace PowerSourcesHudTest
{
	const FPowerSourceStatus* FindOf(const TArray<FPowerSourceStatus>& Sources, const EPowerSourceRefill Refill)
	{
		return Sources.FindByPredicate([Refill](const FPowerSourceStatus& Status) { return Status.Refill == Refill; });
	}

	class FRecordingView : public IPowerSources_View
	{
	public:
		virtual void SetSources(const TArray<FPowerSourceStatus>& Sources) override
		{
			Last = Sources;
			++Pushes;
		}

		TArray<FPowerSourceStatus> Last;
		int32 Pushes = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesHudStatusTest, "TypicalShooter.PowerSources.Hud.Status", ShootingTest::Flags)
bool FPowerSourcesHudStatusTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesHudTest;
	const ShootingTest::FWorldFixture F(true);
	const PowerSourcesTest::FRefillFixture A(F);
	UInventoryItem* Pain = A.Inventory->AddItem(PowerSourcesTest::PainConverter(2, 10.f, 1.f), FHhAxialCoord(0, 0));
	UInventoryItem* Energy = A.Inventory->AddItem(PowerSourcesTest::ItemConverter(EPowerSourceRefill::Battery, 3, 1), FHhAxialCoord(2, -2));
	A.Inventory->AddItem(PowerGridTest::Manifest(EPowerItemType::Source), FHhAxialCoord(-2, 2));

	TArray<FPowerSourceStatus> Sources = PowerSourceStatus::Build(*A.Inventory, A.Refill);
	TestEqual(TEXT("One entry per source with charges"), Sources.Num(), 2);
	const FPowerSourceStatus* PainStatus = FindOf(Sources, EPowerSourceRefill::Pain);
	if (TestNotNull(TEXT("Pain converter listed"), PainStatus))
	{
		TestTrue(TEXT("Full: works, 2 of 2, full bar"), PainStatus->State == EPowerSourceState::Ready
			&& PainStatus->Charge == 2 && PainStatus->Capacity == 2 && PainStatus->Fraction == 1.f && PainStatus->FillRate == 0.f);
	}

	Pain->SetCharge(0);
	Sources = PowerSourceStatus::Build(*A.Inventory, A.Refill);
	PainStatus = FindOf(Sources, EPowerSourceRefill::Pain);
	TestTrue(TEXT("Refilling: empty bar filling at 1 / refill time"), PainStatus && PainStatus->State == EPowerSourceState::Refilling
		&& PainStatus->Fraction == 0.f && FMath::IsNearlyEqual(PainStatus->FillRate, 1.f));
	F.Tick(0.5f);
	PainStatus = FindOf(PowerSourceStatus::Build(*A.Inventory, A.Refill), EPowerSourceRefill::Pain);
	TestTrue(FString::Printf(TEXT("Halfway (%.2f)"), PainStatus ? PainStatus->Fraction : -1.f), PainStatus && FMath::IsNearlyEqual(PainStatus->Fraction, 0.5f, 0.05f));

	Energy->SetCharge(0);
	const FPowerSourceStatus* EnergyStatus = FindOf(PowerSourceStatus::Build(*A.Inventory, A.Refill), EPowerSourceRefill::Battery);
	TestTrue(TEXT("No batteries: waiting, empty bar"), EnergyStatus && EnergyStatus->State == EPowerSourceState::Waiting && EnergyStatus->Fraction == 0.f);
	TestEqual(TEXT("... it says what it lacks"), PowerSourceStatus::DescribeLack(EPowerSourceRefill::Battery).ToString(), FString(TEXT("NO BATTERIES")));
	TestEqual(TEXT("Pain lacks health"), PowerSourceStatus::DescribeLack(EPowerSourceRefill::Pain).ToString(), FString(TEXT("NO HEALTH")));
	TestEqual(TEXT("Soul lacks souls"), PowerSourceStatus::DescribeLack(EPowerSourceRefill::Soul).ToString(), FString(TEXT("NO SOULS")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesHudPresenterTest, "TypicalShooter.CombatHud.PowerSources.Presenter", ShootingTest::Flags)
bool FPowerSourcesHudPresenterTest::RunTest(const FString& Parameters)
{
	using namespace PowerSourcesHudTest;
	const ShootingTest::FWorldFixture F(true);
	const PowerSourcesTest::FRefillFixture A(F);
	UPowerSourcesStatusComponent* Model = NewObject<UPowerSourcesStatusComponent>(A.Character);
	Model->RegisterComponent();
	UInventoryItem* Pain = A.Inventory->AddItem(PowerSourcesTest::PainConverter(2, 10.f, 1.f), FHhAxialCoord(0, 0));

	UPowerSources_Presenter* Presenter = NewObject<UPowerSources_Presenter>();
	const TSharedRef<FRecordingView> View = MakeShared<FRecordingView>();
	Presenter->SetView(View);
	TestEqual(TEXT("No model: an empty list"), View->Last.Num(), 0);
	Presenter->SetModel(Model);
	TestEqual(TEXT("The model's sources are pushed"), View->Last.Num(), 1);

	const int32 Before = View->Pushes;
	Pain->SetCharge(1);
	TestTrue(TEXT("A charge change is pushed"), View->Pushes > Before && View->Last[0].Charge == 1);
	Pain->SetCharge(0);
	TestTrue(TEXT("The refill start is pushed"), View->Last.Num() == 1 && View->Last[0].State == EPowerSourceState::Refilling);
	F.Tick(1.1f);
	TestTrue(TEXT("... and its end"), View->Last[0].State == EPowerSourceState::Ready && View->Last[0].Charge == 2);

	Presenter->SetModel(nullptr);
	TestEqual(TEXT("Model gone: an empty list"), View->Last.Num(), 0);
	TestNotNull(TEXT("The player character has the model"),
		GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UPowerSourcesStatusComponent>());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPowerSourcesHudViewTest, "TypicalShooter.CombatHud.PowerSources.View",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPowerSourcesHudViewTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SPowerSourceList> View = SNew(SPowerSourceList);
	FPowerSourceStatus Ready;
	Ready.Name = FText::FromString(TEXT("Pain Converter"));
	Ready.Refill = EPowerSourceRefill::Pain;
	Ready.Charge = 2;
	Ready.Capacity = 3;
	Ready.Fraction = 2.f / 3.f;
	FPowerSourceStatus Refilling = Ready;
	Refilling.State = EPowerSourceState::Refilling;
	Refilling.Fraction = 0.25f;
	Refilling.FillRate = 0.5f;
	FPowerSourceStatus Waiting = Ready;
	Waiting.Refill = EPowerSourceRefill::Soul;
	Waiting.State = EPowerSourceState::Waiting;
	Waiting.Charge = 0;

	View->SetSources({ Ready, Refilling, Waiting });
	TestEqual(TEXT("A row per source"), View->GetRowCount(), 3);
	TestEqual(TEXT("Name in capitals"), View->GetName(0).ToString(), FString(TEXT("PAIN CONVERTER")));
	TestEqual(TEXT("Working: charges"), View->GetStatusText(0).ToString(), FString(TEXT("2/3")));
	TestEqual(TEXT("Refilling"), View->GetStatusText(1).ToString(), FString(TEXT("REFILL")));
	TestEqual(TEXT("Waiting: what it lacks"), View->GetStatusText(2).ToString(), FString(TEXT("NO SOULS")));
	TestEqual(TEXT("Working: player colour"), View->GetColor(0).GetSpecifiedColor(), HudStyle::Color(EHudColor::Player));
	TestEqual(TEXT("Refilling: interactive colour"), View->GetColor(1).GetSpecifiedColor(), HudStyle::Color(EHudColor::Interactive));
	TestEqual(TEXT("Waiting: danger colour"), View->GetColor(2).GetSpecifiedColor(), HudStyle::Color(EHudColor::Danger));

	const double Now = FPlatformTime::Seconds();
	TestEqual(TEXT("A refill bar advances by itself"), View->GetDisplayedFraction(1, Now + 1.0), 0.75f, 0.05f);
	TestEqual(TEXT("A working bar stays"), View->GetDisplayedFraction(0, Now + 1.0), 2.f / 3.f, 0.01f);

	View->SetSources({});
	TestEqual(TEXT("No sources: no rows"), View->GetRowCount(), 0);
	return true;
}

#endif
