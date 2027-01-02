#include "Enemies/EnemyDeathComponent.h"

#include "Algo/Transform.h"
#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyTankComponent.h"
#include "Engine/World.h"
#include "Floor/FloorSearch.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "Scrap/ScrapSettings.h"
#include "TimerManager.h"

UEnemyDeathComponent::UEnemyDeathComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UEnemyDeathComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UEnemyDeathComponent, bFell);
	DOREPLIFETIME(UEnemyDeathComponent, bDown);
	DOREPLIFETIME(UEnemyDeathComponent, bRemainsLeft);
	DOREPLIFETIME(UEnemyDeathComponent, FallShift);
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
	bFell = true;
	RemoveCollision();
	Body.LandedDelegate.AddUniqueDynamic(this, &UEnemyDeathComponent::HandleLanded);
	Movement.bRunPhysicsWithNoController = true;
	Movement.SetMovementMode(MOVE_Falling);
	OnFall.Broadcast();
	Body.ForceNetUpdate();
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
	FallShift = FindShift(FallsTo, GetDefault<UScrapSettings>()->Room, HeapsAside);
	bDown = true;
	RemoveCollision();
	OnDown.Broadcast(false);
	GetOwner()->ForceNetUpdate();
}

FVector UEnemyDeathComponent::TurnToWorld(const FVector2D& To) const
{
	return FRotator(0.0, GetOwner()->GetActorRotation().Yaw, 0.0).RotateVector(FVector(To, 0.0));
}

FVector UEnemyDeathComponent::FindShift(const FVector2D& To, const double Room, const TConstArrayView<FVector2D> Beside) const
{
	const FVector Fall = TurnToWorld(To);
	const UScrapSettings& Settings = *GetDefault<UScrapSettings>();
	TArray<FVector> Others;
	Algo::Transform(Beside, Others, [this](const FVector2D& Other) { return TurnToWorld(Other); });
	return Fall.IsZero() ? FVector::ZeroVector
		: FloorSearch::FindRoomAside(*GetWorld(), GetOwner()->GetActorLocation(), Fall, Settings.FloorReach, {Room, Settings.StepHeight, Settings.RoomTries}, Others) - Fall;
}

void UEnemyDeathComponent::OnRep_Fell()
{
	// Before BeginPlay: who listens asks IsFalling then.
	if (HasBegunPlay())
	{
		RemoveCollision();
		OnFall.Broadcast();
	}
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

void UEnemyDeathComponent::OnRep_RemainsLeft()
{
	// Before BeginPlay: who shows the body asks AreRemainsLeft then.
	if (HasBegunPlay())
	{
		OnRemainsLeft.Broadcast();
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

TArray<FVector> UEnemyDeathComponent::FindHeapPlaces() const
{
	if (Composition != EEnemyComposition::Robot)
	{
		return {};
	}
	const FVector First = GetOwner()->GetActorLocation() + TurnToWorld(FallsTo) + FallShift;
	TArray<FVector> Places = {First};
	for (const FVector2D& Aside : HeapsAside)
	{
		// Behind a wall: where the first one lies, the piles find room around it.
		FHitResult Floor;
		const FVector Way = TurnToWorld(Aside);
		Places.Add(FloorSearch::FindAside(*GetWorld(), First, Way, GetDefault<UScrapSettings>()->FloorReach, Floor) ? First + Way : First);
	}
	return Places;
}

TArray<FVector> UEnemyDeathComponent::FindRemainsPlaces() const
{
	TArray<FVector> Places = FindHeapPlaces();
	for (const UEnemyTankComponent* Tank : TInlineComponentArray<UEnemyTankComponent*>(GetOwner()))
	{
		Places.Add(GetOwner()->GetActorLocation() + TurnToWorld(Tank->LiesAt) + Tank->GetFallShift());
	}
	return Places;
}

void UEnemyDeathComponent::LeaveRemains() const
{
	UScrapPileSubsystem* Piles = GetWorld()->GetSubsystem<UScrapPileSubsystem>();
	const TArray<FVector> Places = FindHeapPlaces();
	if (!Places.IsEmpty() && Piles)
	{
		Piles->LeaveHeaps(Scrap, Places, GetOwner()->GetActorRotation().Yaw);
	}
}

void UEnemyDeathComponent::LeaveRemainsIn(const float Time)
{
	FTimerHandle Timer;
	GetWorld()->GetTimerManager().SetTimer(Timer, this, &UEnemyDeathComponent::LeaveBesideBody, Time);
}

void UEnemyDeathComponent::LeaveBesideBody()
{
	LeaveRemains();
	bRemainsLeft = true;
	OnRemainsLeft.Broadcast();
	GetOwner()->ForceNetUpdate();
}
