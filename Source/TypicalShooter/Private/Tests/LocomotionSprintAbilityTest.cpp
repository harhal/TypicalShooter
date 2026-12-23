// Sprint, action side (Docs/Features/Locomotion.md, iteration 2b): the sprint ability requests the sprint state while
// its button is held; attacks cancel it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Movement/SprintGameplayAbility.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/AttackTypes.h"
#include "Tests/LocomotionTestFixture.h"
#include "Tests/TestShooting.h"

namespace LocomotionSprintAbilityTest
{
	constexpr int32 SprintInput = static_cast<int32>(EAttackInputID::Sprint);

	FGameplayAbilitySpecHandle GiveSprint(UAbilitySystemComponent& Asc)
	{
		return Asc.GiveAbility(FGameplayAbilitySpec(USprintGameplayAbility::StaticClass(), 1, SprintInput));
	}

	bool IsActive(const UAbilitySystemComponent& Asc, const FGameplayAbilitySpecHandle Handle)
	{
		const FGameplayAbilitySpec* Spec = Asc.FindAbilitySpecFromHandle(Handle);
		return Spec && Spec->IsActive();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionSprintAbilityTest, "TypicalShooter.Locomotion.Sprint.Ability", ShootingTest::Flags)
bool FLocomotionSprintAbilityTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionSprintAbilityTest;
	const ShootingTest::FWorldFixture F(true);
	LocomotionTest::FRunner R(F);
	UAbilitySystemComponent* Asc = R.AddAbilitySystem();
	const FGameplayAbilitySpecHandle Sprint = GiveSprint(*Asc);

	Asc->AbilityLocalInputPressed(SprintInput);
	TestTrue(TEXT("Sprint button activates the ability"), IsActive(*Asc, Sprint));
	TestTrue(TEXT("The ability requests the sprint state"), R.IsSprintRequested());
	R.Run(0.f, 0.5f);
	TestTrue(TEXT("Sprinting while held and running forward"), R.IsSprinting());

	Asc->AbilityLocalInputReleased(SprintInput);
	TestFalse(TEXT("Releasing the button ends the ability"), IsActive(*Asc, Sprint));
	TestFalse(TEXT("The request is withdrawn"), R.IsSprintRequested());
	R.Run(0.f, 0.1f);
	TestFalse(TEXT("No sprint after release"), R.IsSprinting());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionSprintAttackCancelsTest, "TypicalShooter.Locomotion.Sprint.AttackCancels", ShootingTest::Flags)
bool FLocomotionSprintAttackCancelsTest::RunTest(const FString& Parameters)
{
	using namespace LocomotionSprintAbilityTest;
	const ShootingTest::FWorldFixture F(true);
	LocomotionTest::FRunner R(F);
	UAbilitySystemComponent* Asc = R.AddAbilitySystem();
	Asc->AddSpawnedAttribute(NewObject<UAttackAttributeSet>(R.Character));
	const auto Set = [Asc](const EAttackAttribute Attribute, const float Value)
	{
		Asc->SetNumericAttributeBase(UAttackAttributeSet::GetAttribute(EAttackSlot::Primary, Attribute), Value);
	};
	Set(EAttackAttribute::ShotsPerBurst, 1.f);
	Set(EAttackAttribute::DamagePhysical, 1.f);
	Set(EAttackAttribute::ProjectileSpeed, 10000.f);

	const FGameplayAbilitySpecHandle Sprint = GiveSprint(*Asc);
	const FGameplayAbilitySpecHandle Attack = Asc->GiveAbility(FGameplayAbilitySpec(UTestAttackAbility::StaticClass()));

	Asc->AbilityLocalInputPressed(SprintInput);
	R.Run(0.f, 0.3f);
	TestTrue(TEXT("Sprinting before the attack"), R.IsSprinting());

	TestTrue(TEXT("Attack activates"), Asc->TryActivateAbility(Attack));
	TestFalse(TEXT("The attack cancels the sprint ability"), IsActive(*Asc, Sprint));
	TestFalse(TEXT("The sprint request is withdrawn"), R.IsSprintRequested());
	R.Run(0.f, 0.1f);
	TestFalse(TEXT("No sprint after attacking"), R.IsSprinting());
	return true;
}

#endif
