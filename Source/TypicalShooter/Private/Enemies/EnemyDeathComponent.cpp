#include "Enemies/EnemyDeathComponent.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Scrap/ScrapSettings.h"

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

float UEnemyDeathComponent::Begin(const bool bFalls)
{
	ACharacter& Body = *GetOwner<ACharacter>();
	UCharacterMovementComponent& Movement = *Body.GetCharacterMovement();
	Movement.StopMovementImmediately();
	Movement.CurrentRootMotion.Clear(); // a push still going does not carry the dead
	if (!bFalls)
	{
		LieDown();
		return 0.f;
	}
	RemoveCollision();
	Body.LandedDelegate.AddUniqueDynamic(this, &UEnemyDeathComponent::HandleLanded);
	Movement.bRunPhysicsWithNoController = true;
	Movement.SetMovementMode(MOVE_Falling);
	return EstimateFallTime();
}

float UEnemyDeathComponent::EstimateFallTime() const
{
	const ACharacter& Body = *GetOwner<ACharacter>();
	const FVector Feet = Body.GetActorLocation() - Body.GetSimpleCollisionHalfHeight() * FVector::UpVector;
	FHitResult Floor;
	// Nothing under it: as long as the deepest fall that still ends on a floor.
	const double Height = UScrapPileSubsystem::FindFloor(*GetWorld(), Feet, Floor) ? Floor.Distance : GetDefault<UScrapSettings>()->FloorReach;
	const double Gravity = FMath::Abs(Body.GetCharacterMovement()->GetGravityZ());
	return Gravity > 0.0 ? FMath::Sqrt(2.0 * Height / Gravity) : 0.f;
}

void UEnemyDeathComponent::HandleLanded(const FHitResult& Floor)
{
	if (!bDown)
	{
		LieDown();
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
