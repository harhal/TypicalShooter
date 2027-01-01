#include "OfficeWorkers/OfficeWorkerDriveComponent.h"

#include "OfficeWorkers/OfficeWorker.h"

UOfficeWorkerDriveComponent::UOfficeWorkerDriveComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

UOfficeWorkerDriveComponent* UOfficeWorkerDriveComponent::TakeOver(AOfficeWorker& Worker)
{
	if (!Worker.HasAuthority() || Worker.IsActorBeingDestroyed() || IsDriven(Worker))
	{
		return nullptr;
	}
	UOfficeWorkerDriveComponent* Drive = NewObject<UOfficeWorkerDriveComponent>(&Worker);
	Drive->RegisterComponent();
	return Drive;
}

bool UOfficeWorkerDriveComponent::IsDriven(const AOfficeWorker& Worker)
{
	return Worker.FindComponentByClass<UOfficeWorkerDriveComponent>() != nullptr;
}

void UOfficeWorkerDriveComponent::WalkTo(const AActor& NewGoal, const FOfficeWorkerGait& NewGait)
{
}

void UOfficeWorkerDriveComponent::Stop()
{
}

void UOfficeWorkerDriveComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UOfficeWorkerDriveComponent::OnRegister()
{
	Super::OnRegister();
}

void UOfficeWorkerDriveComponent::OnUnregister()
{
	Super::OnUnregister();
}
