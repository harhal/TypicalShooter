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
	const auto HasWay = [this](const AActor& Station) { return !IsSkipped(Station); };
	if (Claim.Take(World, Cargo, Here, SearchDistance, HasWay))
	{
		return Claim.GetReceiver();
	}
	AActor* Taken = FBayClaim::FindNearest(World, Cargo, Here, SearchDistance, HasWay);
	const ICargoReceiver* Receiver = Cast<ICargoReceiver>(Taken);
	return Receiver && FVector::Dist2D(Receiver->GetApproach(), Here) > WaitDistance ? Taken : nullptr;
}

void UServiceRobotComponent::Skip(const AActor& Target)
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (auto It = Skipped.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || It.Value() <= Now)
		{
			It.RemoveCurrent();
		}
	}
	Skipped.Add(&Target, Now + RetryTime);
	if (HasClaimed(&Target))
	{
		LeaveStation();
	}
}

bool UServiceRobotComponent::IsSkipped(const AActor& Target) const
{
	const double* Until = Skipped.Find(&Target);
	return Until && *Until > GetWorld()->GetTimeSeconds();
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
