#include "Blood/BloodTankComponent.h"

#include "Net/UnrealNetwork.h"

UBloodTankComponent::UBloodTankComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBloodTankComponent::Add(const float Amount)
{
	Portions = FMath::Clamp(Portions + Amount, 0.f, Capacity);
	OnRep_Portions();
}

float UBloodTankComponent::TakeAll()
{
	const float Taken = Portions;
	Portions = 0.f;
	OnRep_Portions();
	return Taken;
}

void UBloodTankComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBloodTankComponent, Portions);
}
