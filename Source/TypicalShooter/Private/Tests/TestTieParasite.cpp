#include "Tests/TestTieParasite.h"

#include "Components/CapsuleComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Types/TieStingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Push/PushableComponent.h"
#include "Shooting/HealthComponent.h"

UTestHostLeapAbility::UTestHostLeapAbility()
{
	SetAssetTags(FGameplayTagContainer(EnemyTags::Ability_HostLeap));
	CooldownTag = EnemyTags::Cooldown_HostLeap;
	Cooldown = 0.5f;
	Range = 600.f;
	WindUpTime = 0.5f;
	JumpSpeed = 1200.f;
	JumpTime = 1.f;
	CatchReach = 80.f;
}

UTestTieNipAbility::UTestTieNipAbility()
{
	SetAssetTags(FGameplayTagContainer(EnemyTags::Ability_TieNip));
	CooldownTag = EnemyTags::Cooldown_TieNip;
	Cooldown = 1.f;
	Range = 150.f;
	RaiseTime = 0.5f;
	HoldAimTime = 0.2f;
	ExtendTime = 0.1f;
	RetractTime = 0.2f;
	TipRadius = 10.f;
	Damage = 10.f;
}

UTestTieStingAbility::UTestTieStingAbility()
{
	bFromHost = true;
	Range = 400.f;
}

ATestEnemyTieParasite::ATestEnemyTieParasite(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DeathLifeSpan = 0.1f;
	SeekRange = 1500.f;
	TiredTime = 0.5f;
	StimulationTime = 1.f;
	KnockOffDamage = 60.f;
	HostGait.Speed = 150.f;
	HostGait.TurnSpeed = 180.f;
	HostGait.StepHeight = 40.f;
	HostGait.RepathTime = 0.5f;
	HostStopShare = 0.5f;
	GetCapsuleComponent()->InitCapsuleSize(20.f, 20.f);
	GetHealth()->MaxHealth = 40.f;
	GetAbilities()->Abilities = {UTestHostLeapAbility::StaticClass(), UTestTieNipAbility::StaticClass(), UTestTieStingAbility::StaticClass()};
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	FPushableSettings& Pushing = GetPushable()->Settings;
	Pushing.PushLimit = 500.f;
	Pushing.StunThreshold = 100.f;
	Pushing.StunDuration = 3.f;
	GetSting()->FollowSpeed = 10.f;
}
