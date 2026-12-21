#include "Enemies/WeakSpots/EnemyWeakSpotSparks.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "LevelGen/LevelThemeColors.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace EnemyWeakSpotSparksLook
{
	constexpr int32 Count = 6;
	constexpr float Size = 0.05f;    // cube scale: 5 cm
	constexpr float Speed = 350.f;
	constexpr float Gravity = -900.f;
	constexpr float Glow = 6.f;
}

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
	Age += DeltaSeconds;
	if (Age >= Lifetime)
	{
		Destroy();
		return;
	}
	const float Scale = EnemyWeakSpotSparksLook::Size * (1.f - Age / Lifetime);
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		Velocities[Index].Z += EnemyWeakSpotSparksLook::Gravity * DeltaSeconds;
		Pieces[Index]->AddRelativeLocation(Velocities[Index] * DeltaSeconds);
		Pieces[Index]->SetRelativeScale3D(FVector(Scale));
	}
}

void AEnemyWeakSpotSparks::Build(const FLinearColor& Color)
{
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Levels/Materials/Common/Common/Common/MI_LevelTheme_Lit.MI_LevelTheme_Lit"));
	for (int32 Index = 0; Index < EnemyWeakSpotSparksLook::Count; ++Index)
	{
		UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
		Piece->SetStaticMesh(Cube);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(false);
		Piece->SetupAttachment(GetRootComponent());
		Piece->SetRelativeScale3D(FVector(EnemyWeakSpotSparksLook::Size));
		Piece->RegisterComponent();
		if (UMaterialInstanceDynamic* Mid = Material ? Piece->CreateDynamicMaterialInstance(0, Material) : nullptr)
		{
			Mid->SetVectorParameterValue(FLevelThemeColors::AccentParameter, Color);
			Mid->SetVectorParameterValue(FLevelThemeColors::EmissiveParameter, Color * EnemyWeakSpotSparksLook::Glow);
		}
		Pieces.Add(Piece);
		Velocities.Add((FMath::VRand() + FVector(0.f, 0.f, 0.5f)).GetSafeNormal() * EnemyWeakSpotSparksLook::Speed);
	}
}
