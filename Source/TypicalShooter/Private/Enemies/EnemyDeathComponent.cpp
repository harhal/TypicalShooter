#include "Enemies/EnemyDeathComponent.h"

#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"

UEnemyDeathComponent::UEnemyDeathComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UEnemyDeathComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyDeathComponent, bDown);
}

void UEnemyDeathComponent::BeginPlay()
{
	Super::BeginPlay();
	if (bDown)
	{
		OnDown.Broadcast(true); // to who joins later
	}
}

void UEnemyDeathComponent::Begin(const bool bFalls)
{
	ACharacter& Body = *GetOwner<ACharacter>();
	UCharacterMovementComponent& Movement = *Body.GetCharacterMovement();
	Movement.StopMovementImmediately();
	if (!bFalls)
	{
		LieDown();
		return;
	}
	RemoveCollision();
	Body.LandedDelegate.AddUniqueDynamic(this, &UEnemyDeathComponent::HandleLanded);
	Movement.bRunPhysicsWithNoController = true;
	Movement.SetMovementMode(MOVE_Falling);
}

void UEnemyDeathComponent::HandleLanded(const FHitResult& Floor)
{
	if (bDown)
	{
		return;
	}
	LieDown();
	// It stays as long as one that died on the floor.
	AEnemyCharacter& Enemy = *GetOwner<AEnemyCharacter>();
	if (!Enemy.bBodyStays)
	{
		Enemy.SetLifeSpan(FMath::Max(Enemy.DeathLifeSpan, Enemy.GetLifeSpan()));
	}
}

void UEnemyDeathComponent::LieDown()
{
	GetOwner<ACharacter>()->GetCharacterMovement()->DisableMovement();
	bDown = true;
	RemoveCollision();
	OnDown.Broadcast(false);
	GetOwner()->ForceNetUpdate();
}

void UEnemyDeathComponent::OnRep_Down()
{
	// Before BeginPlay: that does it.
	if (HasBegunPlay())
	{
		RemoveCollision();
		OnDown.Broadcast(false);
	}
}

void UEnemyDeathComponent::RemoveCollision() const
{
	UCapsuleComponent& Capsule = *GetOwner<ACharacter>()->GetCapsuleComponent();
	if (bDown)
	{
		Capsule.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}
	Capsule.SetCollisionResponseToAllChannels(ECR_Ignore);
	Capsule.SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Capsule.SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
}

void UEnemyDeathComponent::LeaveRemains() const
{
	UScrapPileSubsystem* Scrap = GetWorld()->GetSubsystem<UScrapPileSubsystem>();
	if (Composition == EEnemyComposition::Robot && Scrap)
	{
		Scrap->Leave(Pile, GetOwner()->GetActorLocation(), GetOwner()->GetActorRotation().Yaw);
	}
}
