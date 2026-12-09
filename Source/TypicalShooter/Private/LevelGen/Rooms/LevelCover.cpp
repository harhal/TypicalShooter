#include "LevelGen/Rooms/LevelCover.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/SimpleDamageReceiverComponent.h"
#include "UObject/ConstructorHelpers.h"

ALevelCover::ALevelCover()
{
	bReplicates = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body->SetStaticMesh(CubeFinder.Object);
	Body->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	DamageReceiver = CreateDefaultSubobject<USimpleDamageReceiverComponent>(TEXT("DamageReceiver"));
	Material = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray_02.MI_PrototypeGrid_Gray_02")));
	DestructibleMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark.MI_PrototypeGrid_TopDark")));
}

void ALevelCover::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelCover, Length);
	DOREPLIFETIME(ALevelCover, PillarHeight);
	DOREPLIFETIME(ALevelCover, Kind);
	DOREPLIFETIME(ALevelCover, bBroken);
}

void ALevelCover::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateShape();
}

void ALevelCover::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		DamageReceiver->GetDepletedDelegate().AddUObject(this, &ALevelCover::OnDepleted);
	}
	UpdateShape();
}

void ALevelCover::SetKind(const ELevelCoverKind InKind)
{
	Kind = InKind;
	DamageReceiver->MaxDurability = IsDestructible() ? DestructibleDurability : 1.f;
	UpdateShape();
}

bool ALevelCover::IsDestructible() const
{
	return Kind == ELevelCoverKind::DestructibleFull || Kind == ELevelCoverKind::DestructibleHalf;
}

float ALevelCover::GetHeight() const
{
	switch (Kind)
	{
	case ELevelCoverKind::Half:
	case ELevelCoverKind::DestructibleHalf: return HalfHeight;
	case ELevelCoverKind::Pillar: return PillarHeight;
	default: return FullHeight;
	}
}

void ALevelCover::OnDepleted()
{
	if (!IsDestructible())
	{
		DamageReceiver->Restore();
		return;
	}
	bBroken = true;
	UpdateBroken();
}

void ALevelCover::OnRep_Cover()
{
	UpdateShape();
}

void ALevelCover::UpdateShape()
{
	const bool bPillar = Kind == ELevelCoverKind::Pillar;
	const float Height = GetHeight();
	const FVector Size = bPillar ? FVector(PillarSize, PillarSize, Height) : FVector(Thickness, Length, Height);
	Body->SetRelativeLocation(FVector(0.f, 0.f, Height * 0.5f));
	Body->SetRelativeScale3D(Size / 100.f);
	Body->SetMaterial(0, (IsDestructible() ? DestructibleMaterial : Material).LoadSynchronous());
	UpdateBroken();
}

void ALevelCover::UpdateBroken()
{
	Body->SetVisibility(!bBroken);
	Body->SetCollisionEnabled(bBroken ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	if (bBroken)
	{
		// Takes the cover out of the navmesh (generated at runtime).
		Body->SetCanEverAffectNavigation(false);
	}
}
