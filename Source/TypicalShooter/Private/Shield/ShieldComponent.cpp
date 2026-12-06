#include "Shield/ShieldComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "PowerGrid/ReceiverCooldownsComponent.h"
#include "TimerManager.h"

UShieldComponent::UShieldComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UShieldComponent::Raise(const FShieldSnapshot& Snapshot)
{
	if (bUp || !GetWorld())
	{
		return;
	}
	Raised = Snapshot;
	bUp = true;
	Capacity = MaxCapacity = Snapshot.Capacity;
	Duration = Snapshot.Duration;
	EndTime = GetServerTime() + Duration;
	GetWorld()->GetTimerManager().SetTimer(DurationTimer, this, &ThisClass::Lower, FMath::Max(Duration, KINDA_SMALL_NUMBER));
	StateChangedDelegate.Broadcast();
}

void UShieldComponent::Lower()
{
	if (!bUp)
	{
		return;
	}
	bUp = false;
	Capacity = 0.f;
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DurationTimer);
	}
	// The cooldown starts when the shield goes down (R17).
	const AActor* Owner = GetOwner();
	if (UReceiverCooldownsComponent* Cooldowns = Owner ? Owner->FindComponentByClass<UReceiverCooldownsComponent>() : nullptr)
	{
		Cooldowns->StartCooldown(EReceiverSlot::Shield, Raised.Cooldown);
	}
	StateChangedDelegate.Broadcast();
}

FShotDamage UShieldComponent::Absorb(const FShotDamage& Damage)
{
	FShotDamage Passed = Damage;
	const FShieldBehavior* Behavior = bUp ? Raised.Behavior.GetPtr<FShieldBehavior>() : nullptr;
	if (!Behavior)
	{
		return Passed;
	}
	const float Before = Capacity;
	Behavior->Absorb(Passed, Capacity);
	const FReceiverCurse* Curse = Raised.Curse.GetPtr<FReceiverCurse>();
	if (Curse && Capacity < Before && GetOwner())
	{
		Curse->OnShieldBlock(*GetOwner()); // R21
	}
	if (Capacity > 0.f && Capacity < Before)
	{
		StateChangedDelegate.Broadcast();
	}
	else if (Capacity <= 0.f)
	{
		Lower();
	}
	return Passed;
}

float UShieldComponent::GetRemainingTime() const
{
	return bUp ? FMath::Max(static_cast<float>(EndTime - GetServerTime()), 0.f) : 0.f;
}

double UShieldComponent::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void UShieldComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UShieldComponent, bUp);
	DOREPLIFETIME(UShieldComponent, Capacity);
	DOREPLIFETIME(UShieldComponent, MaxCapacity);
	DOREPLIFETIME(UShieldComponent, Duration);
	DOREPLIFETIME(UShieldComponent, EndTime);
}

void UShieldComponent::OnRep_State()
{
	StateChangedDelegate.Broadcast();
}
