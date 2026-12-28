#include "Enemies/Types/EnemyRocket.h"

#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyExplosion.h"
#include "Enemies/Types/EnemyLook.h"
#include "Enemies/Types/EnemyShape.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"

FVector EnemyRocketFlight::GetLocation(const FVector& From, const FVector& To, const float Arc, const float Share)
{
	return FMath::Lerp(From, To, Share) + FVector(0.0, 0.0, Arc * FMath::Sin(UE_PI * Share));
}

AEnemyRocket::AEnemyRocket()
{
	bReplicates = true;
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AEnemyRocket::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyRocket, From);
	DOREPLIFETIME(AEnemyRocket, LandTime);
}

AEnemyRocket* AEnemyRocket::Launch(const TSubclassOf<AEnemyRocket> Class, AEnemyCharacter& Source, const FVector& From, const FVector& Spot)
{
	const FTransform Transform(Spot);
	AEnemyRocket* Rocket = Class ? Source.GetWorld()->SpawnActorDeferred<AEnemyRocket>(Class, Transform, &Source, &Source,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
	if (Rocket)
	{
		Rocket->Source = &Source;
		Rocket->From = From;
		Rocket->LandTime = Rocket->GetServerTime() + Rocket->FlightTime;
		Source.GetDiedDelegate().AddUObject(Rocket, &AEnemyRocket::HandleSourceDied);
		Rocket->FinishSpawning(Transform);
	}
	return Rocket;
}

double AEnemyRocket::GetServerTime() const
{
	const AGameStateBase* GameState = GetWorld()->GetGameState();
	return GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

float AEnemyRocket::GetFlightShare() const
{
	return FlightTime > 0.f ? FMath::Clamp(1.f - static_cast<float>(LandTime - GetServerTime()) / FlightTime, 0.f, 1.f) : 1.f;
}

void AEnemyRocket::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		Arc = FindArc();
		Circle = MakePiece(true);
		Body = MakePiece(false);
		PlaceBody();
	}
}

void AEnemyRocket::MulticastExploded_Implementation()
{
	OnExploded();
}

void AEnemyRocket::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	PlaceBody();
	if (HasAuthority() && GetFlightShare() >= 1.f)
	{
		Explode();
	}
}

void AEnemyRocket::Explode()
{
	if (AEnemyCharacter* Enemy = Source.Get())
	{
		const float Damage = BlastDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Enemy->GetEnemyLevel());
		EnemyExplosion::Explode(*GetWorld(), GetActorLocation() + FVector(0.0, 0.0, BlastHeight), BlastRadius, Damage, Enemy, BlastEdgeShare);
	}
	MulticastExploded();
	Destroy();
}

void AEnemyRocket::HandleSourceDied(AEnemyCharacter* Dead)
{
	Destroy();
}

float AEnemyRocket::FindArc() const
{
	// Over the middle of the way, where the arc is at its top.
	const FVector Middle = 0.5f * (FVector(From) + GetActorLocation());
	FHitResult Ceiling;
	const bool bCeiling = GetWorld()->LineTraceSingleByObjectType(Ceiling, Middle, Middle + FVector(0.0, 0.0, ArcHeight + CeilingGap), ECC_WorldStatic);
	return bCeiling ? FMath::Max(0.f, static_cast<float>(Ceiling.ImpactPoint.Z - Middle.Z) - CeilingGap) : ArcHeight;
}

UStaticMeshComponent* AEnemyRocket::MakePiece(const bool bCircle)
{
	UStaticMeshComponent* Piece = EnemyShape::Make(*this, bCircle ? EEnemyLookShape::Cylinder : EEnemyLookShape::Cube, GetRootComponent());
	Piece->SetCastShadow(false);
	Piece->RegisterComponent();
	EnemyShape::Paint(EnemyShape::CreateMaterial(*Piece), Color, Glow);
	const FVector Size = bCircle ? FVector(2.f * BlastRadius, 2.f * BlastRadius, CircleThickness) : BodySize;
	Piece->SetRelativeScale3D(EnemyShape::GetScale(*Piece, Size));
	Piece->SetRelativeLocation(FVector(0.0, 0.0, bCircle ? 0.5f * CircleThickness + 1.f : 0.f));
	return Piece;
}

void AEnemyRocket::PlaceBody() const
{
	if (!Body)
	{
		return;
	}
	const float Share = GetFlightShare();
	const FVector Now = EnemyRocketFlight::GetLocation(From, GetActorLocation(), Arc, Share);
	const FVector Ahead = EnemyRocketFlight::GetLocation(From, GetActorLocation(), Arc, Share + UE_KINDA_SMALL_NUMBER);
	Body->SetWorldLocationAndRotation(Now, (Ahead - Now).Rotation());
}

#if WITH_EDITOR
EDataValidationResult AEnemyRocket::IsDataValid(FDataValidationContext& Context) const
{
	if (BlastRadius <= 0.f || BlastDamage <= 0.f)
	{
		Context.AddError(INVTEXT("The rocket hurts nobody: Blast Radius, Blast Damage."));
	}
	if (FlightTime <= 0.f)
	{
		Context.AddError(INVTEXT("There is no time to leave the circle: Flight Time."));
	}
	if (Color.GetLuminance() <= 0.f || CircleThickness <= 0.f || BodySize.IsNearlyZero())
	{
		Context.AddError(INVTEXT("The rocket and its circle cannot be seen: Color, Circle Thickness, Body Size."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
