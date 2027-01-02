#include "Tests/TestScavenger.h"

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/ServiceRobots/ServiceRobotAlertComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Recycling/CargoComponent.h"
#include "Recycling/RecyclingTags.h"
#include "Recycling/ServiceRobotComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/TestEnemies.h"

UTestDockAbility::UTestDockAbility()
{
	SetAssetTags(FGameplayTagContainer(EnemyTags::Ability_Dock));
	Range = 100.f;
	TurnTime = 0.5f;
	EnterTime = 1.f;
}

UTestShredAbility::UTestShredAbility()
{
	SetAssetTags(FGameplayTagContainer(EnemyTags::Ability_Shred));
	Range = 100.f;
	ShredTime = 0.5f;
}

ATestEnemyScavenger::ATestEnemyScavenger()
{
	DeathLifeSpan = 0.1f;
	GetHealth()->MaxHealth = 100.f;
	GetCargo()->Capacity = 4.f;
	GetCargo()->BayShape = RecyclingTags::Bay_Scavenger;
	GetService()->SearchDistance = 5000.f;
	GetService()->WaitDistance = 400.f;
	GetService()->RetryTime = 2.f;
	GetAlert()->GrudgeTime = 5.f;
	GetAlert()->GrudgeRadius = 500.f;
	GetAbilities()->Abilities = {UTestDockAbility::StaticClass(), UTestShredAbility::StaticClass()};
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
}

void ATestGrippingScavenger::BeginPlay()
{
	TestEnemies::SetAbilities(*this, {TEXT("GA_Enemy_Grip")});
	Super::BeginPlay();
}
