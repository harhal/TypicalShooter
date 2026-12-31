#include "Tests/TestLeech.h"

#include "Blood/BloodTankComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Shooting/HealthComponent.h"

UTestDrinkAbility::UTestDrinkAbility()
{
	SetAssetTags(FGameplayTagContainer(EnemyTags::Ability_Drink));
	Range = 200.f;
	DrinkTime = 0.5f;
}

UTestLeechBiteAbility::UTestLeechBiteAbility()
{
	SetAssetTags(FGameplayTagContainer(EnemyTags::Ability_LeechBite));
	CooldownTag = EnemyTags::Cooldown_LeechBite;
	Cooldown = 0.5f;
	Range = 600.f;
	WindUpTime = 0.5f;
	JumpSpeed = 1200.f;
	JumpTime = 1.f;
	CatchReach = 120.f;
	HoldTime = 0.5f;
}

ATestEnemyLeech::ATestEnemyLeech(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DeathLifeSpan = 0.1f;
	ProvokedTime = 5.f;
	FullSpeedShare = 0.5f;
	HoldOffset = FVector(50.0, 0.0, 0.0);
	GetHealth()->MaxHealth = 100.f;
	GetTank()->Capacity = 2.f;
	GetAbilities()->Abilities = {UTestDrinkAbility::StaticClass(), UTestLeechBiteAbility::StaticClass()};
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
	FEnemyStaggerSettings& Staggering = GetStagger()->Settings;
	Staggering.Threshold = 0.25f;
	Staggering.Window = 1.f;
	Staggering.Duration = 0.8f;
	Staggering.Cooldown = 2.f;
}
