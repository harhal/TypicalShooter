#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/SimpleDamageReceiverComponent.h"

AArenaShotTrigger::AArenaShotTrigger()
{
	DamageReceiver = CreateDefaultSubobject<USimpleDamageReceiverComponent>(TEXT("DamageReceiver"));
}

void AArenaShotTrigger::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		DamageReceiver->GetDepletedDelegate().AddUObject(this, &AArenaShotTrigger::OnDepleted);
	}
}

void AArenaShotTrigger::OnDepleted()
{
	OnUsed();
	if (!IsCounted())
	{
		DamageReceiver->Restore();
	}
}

void AArenaShotTrigger::OnReset()
{
	DamageReceiver->Restore();
}

AArenaTargetTrigger::AArenaTargetTrigger()
{
	Kind = EArenaTriggerKind::Target;
}

AArenaDestructibleTrigger::AArenaDestructibleTrigger()
{
	Kind = EArenaTriggerKind::Destructible;
}

void AArenaDestructibleTrigger::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AArenaDestructibleTrigger, Variant);
}

void AArenaDestructibleTrigger::SetVariant(const FArenaDestructibleVariant& InVariant)
{
	Variant = InVariant;
	if (Variant.Durability > 0.f)
	{
		DamageReceiver->MaxDurability = Variant.Durability;
		DamageReceiver->Restore();
	}
	if (!Variant.Size.IsZero())
	{
		// The middle of the body.
		States->LinkOffset = FVector(0.f, 0.f, Variant.Size.Z * 0.5f);
	}
}

void AArenaDestructibleTrigger::ShowVariant(UStaticMeshComponent* Mesh) const
{
	if (!Mesh)
	{
		return;
	}
	if (UStaticMesh* Look = Variant.Mesh.LoadSynchronous())
	{
		Mesh->SetStaticMesh(Look);
	}
	const UStaticMesh* Shown = Mesh->GetStaticMesh();
	if (!Shown || Variant.Size.IsZero())
	{
		return;
	}
	const FBox Box = Shown->GetBoundingBox();
	const FVector Scale = Variant.Size / Box.GetSize().ComponentMax(FVector(UE_KINDA_SMALL_NUMBER));
	Mesh->SetRelativeScale3D(Scale);
	Mesh->SetRelativeLocation(-FVector(Box.GetCenter().X, Box.GetCenter().Y, Box.Min.Z) * Scale);
}
