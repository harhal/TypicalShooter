#include "LevelGen/Rooms/Puzzles/ArenaShotTrigger.h"

#include "Components/StaticMeshComponent.h"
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
	if (!MarkCounted())
	{
		DamageReceiver->Restore();
	}
}

void AArenaShotTrigger::OnReset()
{
	DamageReceiver->Restore();
}

void AArenaShotTrigger::UpdateLook()
{
	Super::UpdateLook();
	if (bHideWhenCounted)
	{
		Body->SetVisibility(!IsCounted());
		Body->SetCollisionEnabled(IsCounted() ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
}

AArenaTargetTrigger::AArenaTargetTrigger()
{
	Kind = EArenaTriggerKind::Target;
	DamageReceiver->MaxDurability = 0.01f;
	// A standing target board.
	SetBodySize(FVector(10.f, 60.f, 90.f));
}

AArenaDestructibleTrigger::AArenaDestructibleTrigger()
{
	Kind = EArenaTriggerKind::Destructible;
	DamageReceiver->MaxDurability = 150.f;
	bHideWhenCounted = true;
	// A crate.
	SetBodySize(FVector(60.f, 60.f, 60.f));
}
