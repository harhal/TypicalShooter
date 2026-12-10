// Health counter in MVP (Docs/Features/HudStyle.md, iteration 14): UHealthComponent is the model (IHealth_Model),
// UHealth_Presenter pushes its health into an IHealth_View on every change, SHealthCounter draws it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/CombatHud/Health_Presenter.h"
#include "UI/CombatHud/Health_View.h"
#include "UI/Slate/HealthCounter.h"
#include "UI/Style/HudColors.h"

namespace CombatHudHealthTest
{
	struct FFakeView : IHealth_View
	{
		TArray<FHudHealth> Shown;
		virtual void SetHealth(const FHudHealth& Health) override { Shown.Add(Health); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudHealthTest, "TypicalShooter.CombatHud.Health", ShootingTest::Flags)
bool FCombatHudHealthTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	AActor* Actor = Asc->GetOwner();
	Asc->InitAbilityActorInfo(Actor, Actor);
	Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Actor));
	UHealthComponent* Health = NewObject<UHealthComponent>(Actor);
	Health->MaxHealth = 50.f;
	Health->RegisterComponent();

	const TSharedRef<CombatHudHealthTest::FFakeView> View = MakeShared<CombatHudHealthTest::FFakeView>();
	UHealth_Presenter* Presenter = NewObject<UHealth_Presenter>();
	Presenter->SetView(View);
	TestTrue(TEXT("No model: the view shows nothing"), View->Shown.Num() == 1 && View->Shown.Last().Max == 0.f);

	Presenter->SetModel(Health);
	TestEqual(TEXT("Model set: current health pushed"), View->Shown.Last().Health, 50.f);
	TestEqual(TEXT("Model set: max health pushed"), View->Shown.Last().Max, 50.f);

	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 20.f);
	TestEqual(TEXT("Health change pushed"), View->Shown.Last().Health, 20.f);
	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 80.f);
	TestEqual(TEXT("Max health change pushed"), View->Shown.Last().Max, 80.f);

	Presenter->SetModel(nullptr);
	const int32 Pushed = View->Shown.Num();
	TestEqual(TEXT("Model cleared: empty"), View->Shown.Last().Max, 0.f);
	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 10.f);
	TestEqual(TEXT("Old model no longer followed"), View->Shown.Num(), Pushed);

	const TSharedRef<SHealthCounter> Counter = SNew(SHealthCounter);
	Counter->SetHealth({ 14.2f, 50.f });
	TestEqual(TEXT("Counter text, health rounded up"), Counter->GetText().ToString(), FString(TEXT("Health: 15 / 50")));
	TestEqual(TEXT("Counter bar"), Counter->GetFraction().Get(-1.f), 14.2f / 50.f, 0.001f);
	TestEqual(TEXT("Counter colour"), Counter->GetColor().GetSpecifiedColor(), HudColors::ForHealth(14.2f, 50.f));
	Counter->SetHealth(FHudHealth());
	TestEqual(TEXT("No health: no text"), Counter->GetText().ToString(), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudHealthClientTest, "TypicalShooter.CombatHud.HealthArrivesBeforeBeginPlay", ShootingTest::Flags)
bool FCombatHudHealthClientTest::RunTest(const FString& Parameters)
{
	// A client: the HUD follows the pawn before its health component has begun play, and the replicated health arrives
	// before that too (the initial bunch), so no attribute change reaches the component's listeners.
	const ShootingTest::FWorldFixture F(true);
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	AActor* Actor = Asc->GetOwner();
	Actor->SetRole(ROLE_AutonomousProxy);
	Asc->InitAbilityActorInfo(Actor, Actor);
	Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Actor));
	UHealthComponent* Health = NewObject<UHealthComponent>(Actor);

	const TSharedRef<CombatHudHealthTest::FFakeView> View = MakeShared<CombatHudHealthTest::FFakeView>();
	UHealth_Presenter* Presenter = NewObject<UHealth_Presenter>();
	Presenter->SetView(View);
	Presenter->SetModel(Health);
	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 70.f);
	Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 70.f);

	Health->RegisterComponent(); // begins play: the actor already has
	TestEqual(TEXT("The HUD shows the replicated health"), View->Shown.Last().Health, 70.f);
	TestEqual(TEXT("The HUD shows the replicated max health"), View->Shown.Last().Max, 70.f);
	return true;
}

#endif
