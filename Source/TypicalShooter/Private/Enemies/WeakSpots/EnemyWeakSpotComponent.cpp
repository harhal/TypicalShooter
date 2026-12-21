#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/WeakSpots/EnemyWeakSpotSparks.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Style/HudStyle.h"

namespace EnemyWeakSpotLook
{
	const TCHAR* const MarkerMaterialPath = TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit");
	constexpr float MarkerSize = 1.2f;  // cube side in zone radii
	constexpr float Glow = 2.f;
	constexpr float FlashGlow = 8.f;
}

UEnemyWeakSpotComponent::UEnemyWeakSpotComponent()
{
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	CanCharacterStepUpOn = ECB_No;
	InitSphereRadius(15.f);
	SetIsReplicatedByDefault(true); // for the hit multicast
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float UEnemyWeakSpotComponent::GetMultiplier() const
{
	return DamageMultiplier > 0.f ? DamageMultiplier : EnemyWeakSpots::DefaultMultiplier(Kind);
}

UEnemyWeakSpotComponent* UEnemyWeakSpotComponent::FindHit(const AActor& Actor, const FVector& Start,
	const FVector& Direction, const float ShotRadius)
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

	TArray<FEnemyHitPart, TInlineAllocator<4>> Parts = { FEnemyHitPart() }; // the body
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		const UEnemyWeakSpotComponent* Spot = Spots[Index];
		const FVector Center = Spot->GetComponentLocation();
		const double Reach = Spot->GetScaledSphereRadius() + ShotRadius;
		if (FVector::DistSquared(FMath::ClosestPointOnSegment(Center, Start, End), Center) <= Reach * Reach)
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
	if (AEnemyCharacter* Enemy = Cast<AEnemyCharacter>(GetOwner()))
	{
		Enemy->ReactToWeakSpotHit(*this, Location); // the type's reaction (R25), none by default
	}
	MulticastShowHit(Location);
}

void UEnemyWeakSpotComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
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
	if (GetNetMode() != NM_DedicatedServer)
	{
		FlashUntil = World->GetTimeSeconds() + FlashTime;
		ApplyMarkerColor(true);
		SetComponentTickEnabled(true);
		AEnemyWeakSpotSparks::Spawn(*World, Location, HudStyle::Color(MarkerColor));
		if (HitSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, HitSound, Location);
		}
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
	Marker = NewObject<UStaticMeshComponent>(GetOwner());
	Marker->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);
	Marker->SetupAttachment(this);
	Marker->SetRelativeScale3D(FVector(EnemyWeakSpotLook::MarkerSize * GetUnscaledSphereRadius() / 100.f));
	Marker->RegisterComponent();
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, EnemyWeakSpotLook::MarkerMaterialPath))
	{
		MarkerMaterial = Marker->CreateDynamicMaterialInstance(0, Material);
	}
	ApplyMarkerColor(false);
}

void UEnemyWeakSpotComponent::ApplyMarkerColor(const bool bFlash) const
{
	if (!MarkerMaterial)
	{
		return;
	}
	const FLinearColor Color = bFlash ? FLinearColor::White : HudStyle::Color(MarkerColor);
	MarkerMaterial->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Color);
	MarkerMaterial->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter,
		Color * (bFlash ? EnemyWeakSpotLook::FlashGlow : EnemyWeakSpotLook::Glow));
}
