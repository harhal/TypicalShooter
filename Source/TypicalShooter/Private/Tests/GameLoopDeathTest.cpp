// Tests for a player's death in a run (GameLoop R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AbilitySystemComponent.h"
#include "Engine/HitResult.h"
#include "GameLoop/PlayerLifeComponent.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Tests/ShootingTestFixture.h"
#include "TypicalShooterCharacter.h"

namespace GameLoopDeathTest
{
	struct FPlayer
	{
		UAbilitySystemComponent* Asc = nullptr;
		UGasDamageReceiverComponent* Receiver = nullptr;
		UHealthComponent* Health = nullptr;
		UPlayerLifeComponent* Life = nullptr;
		TSharedRef<int32> Died = MakeShared<int32>(0);

		void Hit(const float Amount) const
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			Receiver->ReceiveShotDamage(Damage, FHitResult());
		}

		float Value() const { return Asc->GetNumericAttribute(UHealthAttributeSet::GetHealthAttribute()); }
	};

	/** A playing actor with the player's health setup (refilling, MaxHealth 50) and a life component. */
	FPlayer Spawn(const ShootingTest::FWorldFixture& F)
	{
		FPlayer P;
		P.Asc = F.SpawnWithComponent<UAbilitySystemComponent>();
		AActor* Actor = P.Asc->GetOwner();
		P.Asc->InitAbilityActorInfo(Actor, Actor);
		P.Asc->AddSpawnedAttribute(NewObject<UHealthAttributeSet>(Actor));
		P.Receiver = NewObject<UGasDamageReceiverComponent>(Actor);
		P.Receiver->RegisterComponent();
		P.Health = NewObject<UHealthComponent>(Actor);
		P.Health->MaxHealth = 50.f;
		P.Health->bRefillWhenDepleted = true;
		P.Health->RegisterComponent();
		P.Life = NewObject<UPlayerLifeComponent>(Actor);
		P.Life->RegisterComponent();
		P.Life->GetDiedDelegate().AddLambda([Counter = P.Died](UPlayerLifeComponent&) { ++*Counter; });
		return P;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopDeathPlayerDiesTest, "TypicalShooter.GameLoop.Death.PlayerDies", ShootingTest::Flags)
bool FGameLoopDeathPlayerDiesTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopDeathTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F);
	P.Life->SetMortal(true);
	P.Hit(80.f);
	TestTrue(TEXT("Depleted health kills a mortal player"), P.Life->IsDead());
	TestEqual(TEXT("Died once"), *P.Died, 1);
	F.Tick(0.1f);
	TestEqual(TEXT("No refill after death"), P.Value(), 0.f);
	P.Life->Die();
	TestEqual(TEXT("Dying again does nothing"), *P.Died, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopDeathImmortalRefillsTest, "TypicalShooter.GameLoop.Death.ImmortalRefills", ShootingTest::Flags)
bool FGameLoopDeathImmortalRefillsTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopDeathTest;
	const ShootingTest::FWorldFixture F(true);
	const FPlayer P = Spawn(F);
	P.Hit(80.f);
	F.Tick(0.1f);
	TestFalse(TEXT("Not mortal: no death"), P.Life->IsDead());
	TestEqual(TEXT("Not mortal: refilled"), P.Value(), 50.f);

	P.Life->SetMortal(true);
	P.Life->SetMortal(false);
	P.Hit(80.f);
	F.Tick(0.1f);
	TestFalse(TEXT("Mortal again off: no death"), P.Life->IsDead());
	TestEqual(TEXT("Mortal again off: refilled"), P.Value(), 50.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopDeathCharacterHasLifeTest, "TypicalShooter.GameLoop.Death.CharacterHasLife", ShootingTest::Flags)
bool FGameLoopDeathCharacterHasLifeTest::RunTest(const FString& Parameters)
{
	// The class is abstract: look at its default object's subobject.
	const UPlayerLifeComponent* Life = Cast<UPlayerLifeComponent>(
		GetMutableDefault<ATypicalShooterCharacter>()->GetDefaultSubobjectByName(TEXT("Life")));
	if (TestNotNull(TEXT("The player character has a life component"), Life))
	{
		TestFalse(TEXT("Not mortal by default"), Life->IsMortal());
	}
	return true;
}

#endif
