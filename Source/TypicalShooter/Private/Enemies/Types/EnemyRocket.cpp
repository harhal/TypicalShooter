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

TOptional<FVector> FEnemyRocketFlight::Find(const float SinceRise, const float UntilLanding) const
{
	if (UntilLanding <= FallTime)
	{
		return FVector(Spot.X, Spot.Y, FMath::Lerp(Spot.Z, FallTop, FMath::Clamp(UntilLanding / FallTime, 0.f, 1.f)));
	}
	if (SinceRise >= 0.f && SinceRise <= RiseTime)
	{
		return FVector(From.X, From.Y, FMath::Lerp(From.Z, RiseTop, SinceRise / RiseTime));
	}
	return {};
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
	DOREPLIFETIME(AEnemyRocket, RiseTimestamp);
	DOREPLIFETIME(AEnemyRocket, LandTime);
}

AEnemyRocket* AEnemyRocket::Launch(const TSubclassOf<AEnemyRocket> Class, AEnemyCharacter& Source, const FVector& From, const FVector& Spot,
	const float RiseDelay, const float LandingDelay)
{
	const FTransform Transform(Spot);
	AEnemyRocket* Rocket = Class ? Source.GetWorld()->SpawnActorDeferred<AEnemyRocket>(Class, Transform, &Source, &Source,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn) : nullptr;
	if (Rocket)
	{
		Rocket->Source = &Source;
		Rocket->From = From;
		Rocket->RiseTimestamp = Rocket->GetServerTime() + RiseDelay;
		Rocket->LandTime = Rocket->GetServerTime() + LandingDelay;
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

float AEnemyRocket::GetTimeLeft() const
{
	return FMath::Max(0.f, static_cast<float>(LandTime - GetServerTime()));
}

void AEnemyRocket::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_DedicatedServer)
	{
		Flight = {From, GetActorLocation(), FindTop(From), FindTop(GetActorLocation()), RiseTime, FallTime};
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
	if (HasAuthority() && GetTimeLeft() <= 0.f)
	{
		Explode();
	}
}

void AEnemyRocket::Explode()
{
	if (AEnemyCharacter* Enemy = Source.Get())
	{
		const float Damage = BlastDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Enemy->GetEnemyLevel());
		EnemyExplosion::Explode(*GetWorld(), GetActorLocation() + FVector(0.0, 0.0, BlastHeight), BlastRadius, Damage, Enemy, BlastEdgeShare, BlastPush);
	}
	MulticastExploded();
	Destroy();
}

void AEnemyRocket::HandleSourceDied(AEnemyCharacter* Dead)
{
	Destroy();
}

double AEnemyRocket::FindTop(const FVector& Point) const
{
	FHitResult Ceiling;
	// From a little over the floor, which is not a ceiling.
	const FVector Start = Point + FVector(0.0, 0.0, CeilingGap);
	const bool bCeiling = GetWorld()->LineTraceSingleByObjectType(Ceiling, Start, Start + FVector(0.0, 0.0, TopHeight), ECC_WorldStatic);
	return bCeiling ? FMath::Max(Point.Z, Ceiling.ImpactPoint.Z - CeilingGap) : Point.Z + TopHeight;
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
	const float TimeLeft = GetTimeLeft();
	const TOptional<FVector> Now = Flight.Find(static_cast<float>(GetServerTime() - RiseTimestamp), TimeLeft);
	Body->SetVisibility(Now.IsSet());
	if (Now.IsSet())
	{
		const FVector Ahead = TimeLeft <= FallTime ? FVector::DownVector : FVector::UpVector;
		Body->SetWorldLocationAndRotation(Now.GetValue(), Ahead.Rotation());
	}
}

#if WITH_EDITOR
EDataValidationResult AEnemyRocket::IsDataValid(FDataValidationContext& Context) const
{
	if (BlastRadius <= 0.f || BlastDamage <= 0.f)
	{
		Context.AddError(INVTEXT("The rocket hurts nobody: Blast Radius, Blast Damage."));
	}
	if (RiseTime <= 0.f || FallTime <= 0.f || TopHeight <= 0.f)
	{
		Context.AddError(INVTEXT("The rocket does not fly: Rise Time, Fall Time, Top Height."));
	}
	if (Color.GetLuminance() <= 0.f || CircleThickness <= 0.f || BodySize.IsNearlyZero())
	{
		Context.AddError(INVTEXT("The rocket and its circle cannot be seen: Color, Circle Thickness, Body Size."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
