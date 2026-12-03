#include "Movement/CameraStateEffectsComponent.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "Movement/MovementTags.h"
#include "Movement/TSCharacterMovementComponent.h"

UCameraStateEffectsComponent::UCameraStateEffectsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	StateEffects.Add(MovementTags::Movement_State_Sprinting, { 8.f });
}

float UCameraStateEffectsComponent::TargetFieldOfView(const float BaseFieldOfView, const TMap<FGameplayTag, FCameraStateEffect>& Effects,
	const FGameplayTagContainer& ActiveStates, const bool bEffectsEnabled)
{
	float FieldOfView = BaseFieldOfView;
	if (!bEffectsEnabled)
	{
		return FieldOfView;
	}
	for (const FGameplayTag& State : ActiveStates)
	{
		if (const FCameraStateEffect* Effect = Effects.Find(State))
		{
			FieldOfView += Effect->FieldOfViewOffset;
		}
	}
	return FieldOfView;
}

void UCameraStateEffectsComponent::BeginPlay()
{
	Super::BeginPlay();
	Camera = GetOwner()->FindComponentByClass<UCameraComponent>();
	if (Camera.IsValid())
	{
		BaseFieldOfView = Camera->FieldOfView;
	}
}

void UCameraStateEffectsComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const UTSCharacterMovementComponent* Movement = Character ? Cast<UTSCharacterMovementComponent>(Character->GetCharacterMovement()) : nullptr;
	if (!Camera.IsValid() || !Movement)
	{
		return;
	}
	const float Target = TargetFieldOfView(BaseFieldOfView, StateEffects, Movement->GetActiveStates(), bEnabled);
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, Target, DeltaTime, BlendSpeed));
}
