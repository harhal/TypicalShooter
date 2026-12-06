#include "PowerGrid/ReceiverCooldownsComponent.h"

#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"

UReceiverCooldownsComponent::UReceiverCooldownsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	Cooldowns.SetNum(ReceiverSlots::GetAll().Num());
}

void UReceiverCooldownsComponent::StartCooldown(const EReceiverSlot Slot, const float Seconds)
{
	FReceiverCooldown& Cooldown = Cooldowns[static_cast<int32>(Slot)];
	Cooldown.Duration = FMath::Max(Seconds, 0.f);
	Cooldown.EndTime = GetServerTime() + Cooldown.Duration;
	ChangedDelegate.Broadcast();
}

float UReceiverCooldownsComponent::GetRemaining(const EReceiverSlot Slot) const
{
	const int32 Index = static_cast<int32>(Slot);
	return Cooldowns.IsValidIndex(Index) ? FMath::Max(static_cast<float>(Cooldowns[Index].EndTime - GetServerTime()), 0.f) : 0.f;
}

float UReceiverCooldownsComponent::GetDuration(const EReceiverSlot Slot) const
{
	const int32 Index = static_cast<int32>(Slot);
	return Cooldowns.IsValidIndex(Index) ? Cooldowns[Index].Duration : 0.f;
}

double UReceiverCooldownsComponent::GetServerTime() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	return GameState ? GameState->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.0);
}

void UReceiverCooldownsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UReceiverCooldownsComponent, Cooldowns);
}

void UReceiverCooldownsComponent::OnRep_Cooldowns()
{
	ChangedDelegate.Broadcast();
}
