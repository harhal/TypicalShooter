#include "Enemies/Types/EnemyHazardZone.h"

#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/EnemyLook.h"
#include "Enemies/Types/EnemyShape.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"

AEnemyHazardZone::AEnemyHazardZone()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AEnemyHazardZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyHazardZone, Radius);
	DOREPLIFETIME(AEnemyHazardZone, BurnStart);
	DOREPLIFETIME(AEnemyHazardZone, BurnEnd);
}

void AEnemyHazardZone::Arm(const float InRadius, const float ArmTime, const float BurnTime, const float DamagePerSecond, AActor* InInstigator)
{
	Radius = InRadius;
	BurnStart = GetServerTime() + ArmTime;
	BurnEnd = BurnStart + BurnTime;
	NextDamageTime = BurnStart + DamageInterval;
	Damage = DamagePerSecond * DamageInterval;
	DamageInstigator = InInstigator;
}

bool AEnemyHazardZone::IsBurning() const
{
	const double Now = GetServerTime();
	return BurnEnd > 0.0 && Now >= BurnStart && Now < BurnEnd;
}

void AEnemyHazardZone::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		BuildCircle();
	}
}

void AEnemyHazardZone::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateCircle();
	if (!HasAuthority() || BurnEnd <= 0.0)
	{
		return;
	}
	const double Now = GetServerTime();
	while (DamageInterval > 0.f && NextDamageTime <= Now && NextDamageTime <= BurnEnd)
	{
		Burn();
		NextDamageTime += DamageInterval;
	}
	if (Now >= BurnEnd)
	{
		Destroy();
	}
}

void AEnemyHazardZone::Burn() const
{
	TArray<FOverlapResult> Overlaps;
	const FVector Centre = GetActorLocation() + FVector(0.f, 0.f, 0.5f * ReachHeight);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Centre, FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
		FCollisionShape::MakeCapsule(Radius, 0.5f * ReachHeight + Radius));
	TArray<AActor*> Burnt;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		if (!Actor || !CanBurn(*Actor) || Burnt.Contains(Actor)
			|| FVector::Dist2D(Actor->GetActorLocation(), GetActorLocation()) > Radius)
		{
			continue;
		}
		Burnt.Add(Actor);
		BurnActor(*Actor);
	}
}

void AEnemyHazardZone::BurnActor(AActor& Actor) const
{
	if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(&Actor))
	{
		FShotDamage Hit;
		Hit.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
		Hit.Tags.AddTag(ShootingTags::Damage_Trait_Burning);
		Hit.Instigator = GetDamageInstigator();
		Receiver->ReceiveShotDamage(Hit, FHitResult(&Actor, nullptr, Actor.GetActorLocation(), FVector::UpVector));
	}
}

bool AEnemyHazardZone::CanBurn(const AActor& Actor) const
{
	return !Actor.IsA<AEnemyCharacter>();
}

double AEnemyHazardZone::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void AEnemyHazardZone::BuildCircle()
{
	Circle = EnemyShape::Make(*this, EEnemyLookShape::Cylinder, GetRootComponent());
	Circle->SetCastShadow(false);
	Circle->RegisterComponent();
	CircleMaterial = EnemyShape::CreateMaterial(*Circle);
	UpdateCircle();
}

void AEnemyHazardZone::UpdateCircle() const
{
	if (!Circle)
	{
		return;
	}
	// A flat cylinder of the zone's radius resting on the floor.
	const bool bBurning = IsBurning();
	const float Grow = bBurning ? 1.f : FMath::Clamp(1.f - static_cast<float>(BurnStart - GetServerTime()), MarkStartShare, 1.f);
	const float Width = 2.f * Radius * Grow;
	Circle->SetVisibility(Radius > 0.f);
	Circle->SetRelativeScale3D(EnemyShape::GetScale(*Circle, FVector(Width, Width, Thickness)));
	Circle->SetRelativeLocation(FVector(0.f, 0.f, 0.5f * Thickness + 1.f));
	EnemyShape::Paint(CircleMaterial, Color, bBurning ? BurnGlow : MarkGlow);
}

#if WITH_EDITOR
EDataValidationResult AEnemyHazardZone::IsDataValid(FDataValidationContext& Context) const
{
	if (Color.GetLuminance() <= 0.f || Thickness <= 0.f)
	{
		Context.AddError(INVTEXT("The circle cannot be seen: Color, Thickness."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
