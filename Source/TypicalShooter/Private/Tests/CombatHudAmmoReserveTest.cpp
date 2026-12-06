// Ammo reserve counter in MVP (Docs/Features/HudStyle.md, iteration 15): UAmmoReserveComponent is the model
// (IAmmoReserve_Model, follows the reserve attributes), UAmmoReserve_Presenter pushes the non-empty reserves into an
// IAmmoReserve_View on every change, SAmmoReserveCounter draws them.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Shooting/AmmoAttributeSet.h"
#include "Shooting/AmmoReserveComponent.h"
#include "Shooting/ShootingTags.h"
#include "Tests/ShootingTestFixture.h"
#include "UI/CombatHud/AmmoReserve_Presenter.h"
#include "UI/CombatHud/AmmoReserve_View.h"
#include "UI/Slate/AmmoReserveCounter.h"

namespace CombatHudAmmoReserveTest
{
	struct FFakeView : IAmmoReserve_View
	{
		TArray<TArray<FHudAmmoReserve>> Shown;
		virtual void SetReserves(const TArray<FHudAmmoReserve>& Reserves) override { Shown.Add(Reserves); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCombatHudAmmoReserveTest, "TypicalShooter.CombatHud.AmmoReserve", ShootingTest::Flags)
bool FCombatHudAmmoReserveTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	UAbilitySystemComponent* Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
	AActor* Actor = Asc->GetOwner();
	Asc->InitAbilityActorInfo(Actor, Actor);
	Asc->AddSpawnedAttribute(NewObject<UAmmoAttributeSet>(Actor));
	UAmmoReserveComponent* Reserve = NewObject<UAmmoReserveComponent>(Actor);
	Reserve->RegisterComponent();
	const FGameplayAttribute Bullets = UAmmoAttributeSet::GetReserveAttribute(ShootingTags::Ammo_Bullet);
	const FGameplayAttribute Particles = UAmmoAttributeSet::GetReserveAttribute(ShootingTags::Ammo_Particle);

	const TSharedRef<CombatHudAmmoReserveTest::FFakeView> View = MakeShared<CombatHudAmmoReserveTest::FFakeView>();
	UAmmoReserve_Presenter* Presenter = NewObject<UAmmoReserve_Presenter>();
	Presenter->SetView(View);
	TestTrue(TEXT("No model: nothing shown"), View->Shown.Num() == 1 && View->Shown.Last().IsEmpty());

	Presenter->SetModel(Reserve);
	TestTrue(TEXT("Empty reserve: nothing shown"), View->Shown.Last().IsEmpty());

	Asc->SetNumericAttributeBase(Bullets, 30.f);
	Asc->SetNumericAttributeBase(Particles, 12.f);
	if (TestEqual(TEXT("Reserve changes pushed, one line per non-empty kind"), View->Shown.Last().Num(), 2))
	{
		TestEqual(TEXT("Kind name"), View->Shown.Last()[0].Kind.ToString(), FString(TEXT("Bullet")));
		TestEqual(TEXT("Amount"), View->Shown.Last()[0].Amount, 30);
		TestEqual(TEXT("Second kind"), View->Shown.Last()[1].Amount, 12);
	}

	Presenter->SetModel(nullptr);
	const int32 Pushed = View->Shown.Num();
	TestTrue(TEXT("Model cleared: nothing shown"), View->Shown.Last().IsEmpty());
	Asc->SetNumericAttributeBase(Bullets, 5.f);
	TestEqual(TEXT("Old model no longer followed"), View->Shown.Num(), Pushed);

	const TSharedRef<SAmmoReserveCounter> Counter = SNew(SAmmoReserveCounter);
	Counter->SetReserves({ { FText::FromString(TEXT("Bullet")), 30 }, { FText::FromString(TEXT("Particle")), 12 } });
	TestEqual(TEXT("Counter text"), Counter->GetText().ToString(), FString(TEXT("Bullet: 30\nParticle: 12")));
	return true;
}

#endif
