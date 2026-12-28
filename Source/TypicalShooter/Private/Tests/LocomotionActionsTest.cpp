// One-shot character animations (Docs/Features/Locomotion.md, iteration 6): an anim set per character type maps action
// tags to montages per view; UCharacterActionAnimComponent::PlayAction plays them (replicated, cosmetic). Shots play
// Action.Fire; the interaction plays Action.Interact.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterActionTags.h"
#include "Animation/CharacterAnimSet.h"
#include "Enemies/EnemyCharacter.h"
#include "Shooting/AttackAttributeSet.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Components/SkeletalMeshComponent.h"
#include "Tests/LocomotionTestFixture.h"
#include "Tests/StartingItemsTestContent.h"
#include "TypicalShooterCharacter.h"
#include "Tests/TestEnemies.h"
#include "Tests/TestShooting.h"

namespace LocomotionActionsTest
{
	/** Adds an action component to the runner and records the actions it plays. */
	TSharedRef<TArray<FGameplayTag>> AddRecordedActions(const LocomotionTest::FRunner& R)
	{
		UCharacterActionAnimComponent* Actions = NewObject<UCharacterActionAnimComponent>(R.Character);
		Actions->RegisterComponent();
		TSharedRef<TArray<FGameplayTag>> Played = MakeShared<TArray<FGameplayTag>>();
		Actions->GetActionPlayedDelegate().AddLambda([Played](const FGameplayTag Action) { Played->Add(Action); });
		return Played;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionAnimSetTest, "TypicalShooter.Locomotion.Actions.AnimSetLookup", ShootingTest::Flags)
bool FLocomotionAnimSetTest::RunTest(const FString& Parameters)
{
	UCharacterAnimSet* Set = NewObject<UCharacterAnimSet>();
	UAnimMontage* BodyFire = NewObject<UAnimMontage>();
	UAnimMontage* ArmsFire = NewObject<UAnimMontage>();
	Set->ThirdPersonActions.Add(CharacterActionTags::Action_Fire, BodyFire);
	Set->FirstPersonActions.Add(CharacterActionTags::Action_Fire, ArmsFire);

	TestTrue(TEXT("Third person montage"), Set->FindMontage(CharacterActionTags::Action_Fire, ECharacterView::ThirdPerson) == BodyFire);
	TestTrue(TEXT("First person montage"), Set->FindMontage(CharacterActionTags::Action_Fire, ECharacterView::FirstPerson) == ArmsFire);
	TestNull(TEXT("No montage for an unset action"), Set->FindMontage(CharacterActionTags::Action_Interact, ECharacterView::ThirdPerson));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionPlayActionTest, "TypicalShooter.Locomotion.Actions.PlayAction", ShootingTest::Flags)
bool FLocomotionPlayActionTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	const LocomotionTest::FRunner R(F);
	const TSharedRef<TArray<FGameplayTag>> Played = LocomotionActionsTest::AddRecordedActions(R);
	UCharacterActionAnimComponent* Actions = R.Character->FindComponentByClass<UCharacterActionAnimComponent>();

	Actions->PlayAction(CharacterActionTags::Action_Interact);
	Actions->PlayLocalAction(CharacterActionTags::Action_Fire);
	TestEqual(TEXT("Both actions played once each"), Played->Num(), 2);
	TestTrue(TEXT("Server action"), Played->Contains(CharacterActionTags::Action_Interact));
	TestTrue(TEXT("Locally started action"), Played->Contains(CharacterActionTags::Action_Fire));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionHeldActionTest, "TypicalShooter.Locomotion.Actions.HeldActionLoops", ShootingTest::Flags)
bool FLocomotionHeldActionTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	UAnimMontage* Montage = LoadObject<UAnimMontage>(nullptr, TEXT("/Game/Characters/Animations/Common/Common/Common/AM_Rifle_Fire.AM_Rifle_Fire"));
	ATypicalShooterCharacter* Player = F.World->SpawnActor<ATypicalShooterCharacter>(LoadClass<ATypicalShooterCharacter>(nullptr, StartingItemsTest::CharacterPath));
	UAnimInstance* Anim = Player ? Player->GetMesh()->GetAnimInstance() : nullptr;
	if (!TestNotNull(TEXT("A montage"), Montage) || !TestNotNull(TEXT("A player with an animated body"), Anim))
	{
		return false;
	}
	UCharacterActionAnimComponent* Actions = Player->FindComponentByClass<UCharacterActionAnimComponent>();
	Actions->AnimSet = NewObject<UCharacterAnimSet>(Actions);
	Actions->AnimSet->ThirdPersonActions.Add(CharacterActionTags::Action_CoolWeapon, Montage);
	Actions->SetHeldAction(CharacterActionTags::Action_CoolWeapon);
	const FName Last = Montage->GetSectionName(Montage->GetNumSections() - 1);
	const FAnimMontageInstance* Playing = Anim->GetActiveInstanceForMontage(Montage);
	if (TestNotNull(TEXT("The held action plays"), Playing))
	{
		TestEqual(TEXT("... and its last section goes on for ever"), Playing->GetNextSection(), Last);
	}
	Actions->SetHeldAction(FGameplayTag());
	TestFalse(TEXT("Let go, it stops"), Anim->Montage_IsActive(Montage));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionFireActionTest, "TypicalShooter.Locomotion.Actions.ShotPlaysFire", ShootingTest::Flags)
bool FLocomotionFireActionTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	LocomotionTest::FRunner R(F);
	const TSharedRef<TArray<FGameplayTag>> Played = LocomotionActionsTest::AddRecordedActions(R);
	UAbilitySystemComponent* Asc = R.AddAbilitySystem();
	Asc->AddSpawnedAttribute(NewObject<UAttackAttributeSet>(R.Character));
	Asc->SetNumericAttributeBase(UAttackAttributeSet::GetAttribute(EAttackSlot::Primary, EAttackAttribute::ShotsPerBurst), 1.f);
	Asc->SetNumericAttributeBase(UAttackAttributeSet::GetAttribute(EAttackSlot::Primary, EAttackAttribute::ProjectileSpeed), 10000.f);
	const FGameplayAbilitySpecHandle Attack = Asc->GiveAbility(FGameplayAbilitySpec(UTestAttackAbility::StaticClass()));

	TestTrue(TEXT("Attack activates"), Asc->TryActivateAbility(Attack));
	TestTrue(TEXT("The shot plays the fire action"), Played->Contains(CharacterActionTags::Action_Fire));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLocomotionActionsOnCharactersTest, "TypicalShooter.Locomotion.Actions.OnCharacters", ShootingTest::Flags)
bool FLocomotionActionsOnCharactersTest::RunTest(const FString& Parameters)
{
	TestNotNull(TEXT("Player plays actions"), GetDefault<ATypicalShooterCharacter>()->FindComponentByClass<UCharacterActionAnimComponent>());
	TestNotNull(TEXT("Enemies play actions"), GetDefault<ATestEnemy>()->FindComponentByClass<UCharacterActionAnimComponent>());
	return true;
}

#endif
