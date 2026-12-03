#include "Animation/TSLocomotionAnimInstance.h"

#include "GameFramework/Character.h"

void UTSLocomotionAnimInstance::NativeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	if (const ACharacter* Character = Cast<ACharacter>(TryGetPawnOwner()))
	{
		Inputs = LocomotionAnimState::Gather(*Character);
	}
}

void UTSLocomotionAnimInstance::NativeThreadSafeUpdateAnimation(const float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
	Locomotion = LocomotionAnimState::Compute(Inputs, Locomotion);
}
