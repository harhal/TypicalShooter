#include "Recycling/ServiceRobotComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"
#include "Recycling/CargoReceiver.h"

UServiceRobotComponent::UServiceRobotComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

AActor* UServiceRobotComponent::ChooseStation(const UCargoComponent& Cargo)
{
	UWorld& World = *GetWorld();
	const FVector Here = GetOwner()->GetActorLocation();
	if (AActor* Claimed = Claim.GetReceiver())
	{
		return Claimed;
	}
	if (Claim.Take(World, Cargo, Here, SearchDistance))
	{
		return Claim.GetReceiver();
	}
	AActor* Taken = FBayClaim::FindNearest(World, Cargo, Here, SearchDistance);
	const ICargoReceiver* Receiver = Cast<ICargoReceiver>(Taken);
	return Receiver && FVector::Dist2D(Receiver->GetApproach(), Here) > WaitDistance ? Taken : nullptr;
}

void UServiceRobotComponent::SetDockPhase(const EDockPhase Phase)
{
	if (DockPhase != Phase)
	{
		DockPhase = Phase;
		OnRep_DockPhase();
	}
}

void UServiceRobotComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LeaveStation();
	Super::EndPlay(EndPlayReason);
}

void UServiceRobotComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UServiceRobotComponent, DockPhase);
}
