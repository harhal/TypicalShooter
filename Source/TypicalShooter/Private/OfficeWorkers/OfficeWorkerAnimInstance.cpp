#include "OfficeWorkers/OfficeWorkerAnimInstance.h"

#include "GameFramework/Actor.h"

void UOfficeWorkerAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	const AActor* Worker = GetOwningActor();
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
	WalkRate = ClipSpeed > 0.f ? Speed / ClipSpeed : 1.f;
}
