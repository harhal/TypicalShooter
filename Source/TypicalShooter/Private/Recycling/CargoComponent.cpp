#include "Recycling/CargoComponent.h"

#include "Net/UnrealNetwork.h"

UCargoComponent::UCargoComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

float UCargoComponent::GetAmount() const
{
	float Sum = 0.f;
	for (const FCargoUnits& Units : Held)
	{
		Sum += Units.Amount;
	}
	return Sum;
}

float UCargoComponent::Add(const FGameplayTag& Kind, const float Amount)
{
	const float Added = FMath::Clamp(Amount, 0.f, GetRoom());
	if (Added > 0.f)
	{
		Recycling::Merge(Held, Kind, Added);
		OnRep_Held();
	}
	return Added;
}

TArray<FCargoUnits> UCargoComponent::TakeAll()
{
	TArray<FCargoUnits> Taken = MoveTemp(Held);
	Held.Reset();
	OnRep_Held();
	return Taken;
}

void UCargoComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UCargoComponent, Held);
}
