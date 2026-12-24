#include "Enemies/WeakSpots/EnemyWeakSpotSparks.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/EnemyLook.h"
#include "Enemies/Types/EnemyShape.h"
#include "Enemies/WeakSpots/EnemyWeakSpotSettings.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

AEnemyWeakSpotSparks::AEnemyWeakSpotSparks()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

AEnemyWeakSpotSparks* AEnemyWeakSpotSparks::Spawn(UWorld& World, const FVector& Location, const FLinearColor& Color)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AEnemyWeakSpotSparks* Sparks = World.SpawnActor<AEnemyWeakSpotSparks>(Location, FRotator::ZeroRotator, Params);
	if (Sparks)
	{
		Sparks->Build(Color);
	}
	return Sparks;
}

void AEnemyWeakSpotSparks::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FEnemyWeakSpotSparksLook& Look = GetDefault<UEnemyWeakSpotSettings>()->Sparks;
	Age += DeltaSeconds;
	if (Age >= Look.Lifetime)
	{
		Destroy();
		return;
	}
	const FVector Size(Look.Size * (1.f - Age / Look.Lifetime));
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		Velocities[Index].Z += Look.Gravity * DeltaSeconds;
		Pieces[Index]->AddRelativeLocation(Velocities[Index] * DeltaSeconds);
		Pieces[Index]->SetRelativeScale3D(EnemyShape::GetScale(*Pieces[Index], Size));
	}
}

void AEnemyWeakSpotSparks::Build(const FLinearColor& Color)
{
	const FEnemyWeakSpotSparksLook& Look = GetDefault<UEnemyWeakSpotSettings>()->Sparks;
	for (int32 Index = 0; Index < Look.Count; ++Index)
	{
		UStaticMeshComponent* Piece = EnemyShape::Make(*this, EEnemyLookShape::Cube, GetRootComponent());
		Piece->SetCastShadow(false);
		Piece->SetRelativeScale3D(EnemyShape::GetScale(*Piece, FVector(Look.Size)));
		Piece->RegisterComponent();
		EnemyShape::Paint(EnemyShape::CreateMaterial(*Piece), Color, Look.Glow);
		Pieces.Add(Piece);
		Velocities.Add((FMath::VRand() + FVector(0.f, 0.f, Look.UpBias)).GetSafeNormal() * Look.Speed);
	}
}
