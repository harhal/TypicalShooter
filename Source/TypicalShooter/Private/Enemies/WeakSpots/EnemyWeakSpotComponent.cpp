#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyBodyBone.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/EnemyLook.h"
#include "Enemies/Types/EnemyShape.h"
#include "Enemies/WeakSpots/EnemyWeakSpotSettings.h"
#include "Enemies/WeakSpots/EnemyWeakSpotSparks.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Style/HudStyle.h"

UEnemyWeakSpotComponent::UEnemyWeakSpotComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
	SetIsReplicatedByDefault(true); // for the hit multicast
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float UEnemyWeakSpotComponent::GetMultiplier() const
{
	return DamageMultiplier > 0.f ? DamageMultiplier : EnemyWeakSpots::DefaultMultiplier(Kind);
}

UEnemyWeakSpotComponent* UEnemyWeakSpotComponent::FindHit(const AActor& Actor, const FVector& Start,
	const FVector& Direction, const float ShotRadius, const UPrimitiveComponent* HitPart)
{
	const TInlineComponentArray<UEnemyWeakSpotComponent*> Spots(&Actor);
	if (Spots.IsEmpty())
	{
		return nullptr;
	}
	// The straight path through the whole actor: from Start past the far side of its bounds.
	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	const FVector Dir = Direction.GetSafeNormal();
	const FVector End = Start + Dir * (FVector::Dist(Start, Origin) + Extent.Size() * 2.0);

	TArray<FEnemyHitPart> Parts = { FEnemyHitPart() }; // the body
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		const UEnemyWeakSpotComponent* Spot = Spots[Index];
		const FVector Center = Spot->GetComponentLocation();
		const double Reach = Spot->GetScaledSphereRadius() + ShotRadius;
		const UEnemyBodyPartComponent* Part = Cast<UEnemyBodyPartComponent>(Spot->GetAttachParent());
		if (Part ? Part == HitPart : FVector::DistSquared(FMath::ClosestPointOnSegment(Center, Start, End), Center) <= Reach * Reach)
		{
			Parts.Add({ Index, Spot->GetMultiplier() });
		}
	}
	const TOptional<FEnemyHitPart> Hit = EnemyWeakSpots::PickHit(Parts);
	return Hit.IsSet() && Hit->Zone != INDEX_NONE ? Spots[Hit->Zone] : nullptr;
}


bool UEnemyWeakSpotComponent::IsFlashing() const
{
	const UWorld* World = GetWorld();
	return World && FlashUntil > World->GetTimeSeconds();
}

void UEnemyWeakSpotComponent::NotifyHit(const FVector& Location)
{
	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner()); Enemy && !Enemy->IsInvulnerable())
	{
		Enemy->ReactToWeakSpotHit(*this, Location); // the type's reaction (R25), none by default
	}
	MulticastShowHit(Location);
}

void UEnemyWeakSpotComponent::BeginPlay()
{
	Super::BeginPlay();
	FTransform BoneOnCapsule;
	if (USkeletalMeshComponent* Body = EnemyBodyBone::Find(*GetOwner(), BodyBone, BoneOnCapsule))
	{
		SetRelativeTransform(GetRelativeTransform().GetRelativeTransform(BoneOnCapsule));
		AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, BodyBone);
	}
	if (!bCrosshairOnly && GetNetMode() != NM_DedicatedServer)
	{
		BuildMarker();
	}
}

void UEnemyWeakSpotComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IsFlashing())
	{
		ApplyMarkerColor(false);
		SetComponentTickEnabled(false);
	}
}

void UEnemyWeakSpotComponent::MulticastShowHit_Implementation(const FVector_NetQuantize Location)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (!bCrosshairOnly && GetNetMode() != NM_DedicatedServer)
	{
		FlashUntil = World->GetTimeSeconds() + GetDefault<UEnemyWeakSpotSettings>()->FlashTime;
		ApplyMarkerColor(true);
		SetComponentTickEnabled(true);
		AEnemyWeakSpotSparks::Spawn(*World, Location, HudStyle::Color(MarkerColor));
	}
	if (HitSound && GetNetMode() != NM_DedicatedServer)
	{
		UGameplayStatics::PlaySoundAtLocation(this, HitSound, Location);
	}
	HitNative.Broadcast(*this, Location);
	OnHit.Broadcast(this, Location);
}

void UEnemyWeakSpotComponent::BuildMarker()
{
	if (Marker || !GetOwner())
	{
		return;
	}
	const UEnemyWeakSpotSettings& Settings = *GetDefault<UEnemyWeakSpotSettings>();
	Marker = EnemyShape::Make(*GetOwner(), EEnemyLookShape::Cube, this);
	Marker->SetCastShadow(false);
	Marker->SetRelativeScale3D(EnemyShape::GetScale(*Marker, FVector(Settings.MarkerSize * GetUnscaledSphereRadius())));
	Marker->RegisterComponent();
	MarkerMaterial = EnemyShape::CreateMaterial(*Marker);
	ApplyMarkerColor(false);
}

void UEnemyWeakSpotComponent::ApplyMarkerColor(const bool bFlash) const
{
	const UEnemyWeakSpotSettings& Settings = *GetDefault<UEnemyWeakSpotSettings>();
	EnemyShape::Paint(MarkerMaterial, bFlash ? FLinearColor::White : HudStyle::Color(MarkerColor), bFlash ? Settings.FlashGlow : Settings.MarkerGlow);
}
