#include "Enemies/Types/EnemyHazardZone.h"

#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "UI/Style/HudStyle.h"

namespace EnemyHazardZoneLook
{
	const TCHAR* const MaterialPath = TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit");
	/** The circle is a flat cylinder this thick (cm), just above the floor. */
	constexpr float Thickness = 2.f;
	constexpr float MarkGlow = 1.f;
	constexpr float BurnGlow = 8.f;
	/** Who stands in it: this high above the floor counts. */
	constexpr float ReachHeight = 200.f;
}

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
	while (NextDamageTime <= Now && NextDamageTime <= BurnEnd)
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
	using namespace EnemyHazardZoneLook;
	TArray<FOverlapResult> Overlaps;
	const FVector Centre = GetActorLocation() + FVector(0.f, 0.f, 0.5f * ReachHeight);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Centre, FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
		FCollisionShape::MakeCapsule(Radius, 0.5f * ReachHeight + Radius));
	TArray<AActor*> Burnt;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Actor = Overlap.GetActor();
		// The caster's fire is for the player: enemies (its allies) walk through it unhurt.
		if (!Actor || Actor->IsA<AEnemyCharacter>() || Burnt.Contains(Actor)
			|| FVector::Dist2D(Actor->GetActorLocation(), GetActorLocation()) > Radius)
		{
			continue;
		}
		if (IShotDamageReceiver* Receiver = IShotDamageReceiver::FindOnActor(Actor))
		{
			Burnt.Add(Actor);
			FShotDamage Hit;
			Hit.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage);
			Hit.Instigator = DamageInstigator.Get();
			Receiver->ReceiveShotDamage(Hit, FHitResult(Actor, nullptr, Actor->GetActorLocation(), FVector::UpVector));
		}
	}
}

double AEnemyHazardZone::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void AEnemyHazardZone::BuildCircle()
{
	Circle = NewObject<UStaticMeshComponent>(this);
	Circle->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
	Circle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Circle->SetCastShadow(false);
	Circle->SetupAttachment(GetRootComponent());
	Circle->RegisterComponent();
	if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, EnemyHazardZoneLook::MaterialPath))
	{
		CircleMaterial = Circle->CreateDynamicMaterialInstance(0, Material);
	}
	UpdateCircle();
}

void AEnemyHazardZone::UpdateCircle() const
{
	using namespace EnemyHazardZoneLook;
	if (!Circle)
	{
		return;
	}
	// The basic cylinder is 100 cm wide and high, centred: scale to the radius, flat, resting on the floor.
	const bool bBurning = IsBurning();
	const float Grow = bBurning ? 1.f : FMath::Clamp(1.f - static_cast<float>(BurnStart - GetServerTime()), 0.5f, 1.f);
	Circle->SetVisibility(Radius > 0.f);
	Circle->SetRelativeScale3D(FVector(2.f * Radius * Grow / 100.f, 2.f * Radius * Grow / 100.f, Thickness / 100.f));
	Circle->SetRelativeLocation(FVector(0.f, 0.f, 0.5f * Thickness + 1.f));
	if (CircleMaterial)
	{
		const FLinearColor Color = HudStyle::Color(EHudColor::Danger);
		CircleMaterial->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Color);
		CircleMaterial->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, Color * (bBurning ? BurnGlow : MarkGlow));
	}
}
