#include "OfficeWorkers/OfficeWorkerAnimInstance.h"

#include "OfficeWorkers/OfficeWorker.h"

void UOfficeWorkerAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const AOfficeWorker* Worker = Cast<AOfficeWorker>(GetOwningActor());
	if (!Worker || DeltaSeconds <= 0.f)
	{
		return;
	}
	const FVector Place = Worker->GetActorLocation();
	const float Seen = bPlaced ? static_cast<float>(FVector::Dist2D(Place, LastPlace)) / DeltaSeconds : 0.f;
	LastPlace = Place;
	bPlaced = true;
	Speed = FMath::FInterpTo(Speed, Seen, DeltaSeconds, SpeedSmoothing);
	bWalking = Speed > WalkSpeed;
	bLed = Worker->IsLed();
	const float MadeFor = bLed ? LedClipSpeed : ClipSpeed;
	WalkRate = MadeFor > 0.f ? Speed / MadeFor : 1.f;
}
