#include "OfficeWorkers/OfficeWorkerLayOffComponent.h"

#include "Engine/World.h"
#include "OfficeWorkers/LaidOffSign.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "TimerManager.h"

UOfficeWorkerLayOffComponent& UOfficeWorkerLayOffComponent::PutOn(AOfficeWorker& Worker, const TSubclassOf<ALaidOffSign> SignClass)
{
	UOfficeWorkerLayOffComponent* Component = NewObject<UOfficeWorkerLayOffComponent>(&Worker);
	Component->Sign = SignClass;
	Component->RegisterComponent();
	return *Component;
}

void UOfficeWorkerLayOffComponent::LayOffIn(const float Seconds)
{
	GetWorld()->GetTimerManager().SetTimer(Timer, this, &UOfficeWorkerLayOffComponent::LayOff, Seconds, false);
}

void UOfficeWorkerLayOffComponent::LayOff()
{
	AActor* Worker = GetOwner();
	if (!Worker || Worker->IsActorBeingDestroyed())
	{
		return;
	}
	if (Sign)
	{
		GetWorld()->SpawnActor<ALaidOffSign>(Sign, Worker->GetActorLocation() + FVector(0.0, 0.0, Worker->GetSimpleCollisionHalfHeight()), FRotator::ZeroRotator);
	}
	Worker->Destroy();
}
