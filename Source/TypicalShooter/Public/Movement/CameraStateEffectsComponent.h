// Camera reactions to movement states (Docs/Features/Locomotion.md, R7, "Камера FP"): while a Movement.State.* is
// active, its effect shifts the owner's camera (sprint: wider field of view), blended in and out. A new state's camera
// effect = a new entry in StateEffects. Cosmetic and local: only the owner's camera matters.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CameraStateEffectsComponent.generated.h"

class UCameraComponent;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FCameraStateEffect
{
	GENERATED_BODY()

	/** Added to the camera's field of view while the state is active, degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera")
	float FieldOfViewOffset = 0.f;
};

UCLASS(ClassGroup = (Movement), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UCameraStateEffectsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCameraStateEffectsComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (Categories = "Movement.State"))
	TMap<FGameplayTag, FCameraStateEffect> StateEffects;

	/** Interpolation speed of the blend (FMath::FInterpTo). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera", meta = (ClampMin = "0.1"))
	float BlendSpeed = 8.f;

	/** Off: the camera stays at its base values (motion comfort setting). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	bool bEnabled = true;

	/** Base field of view plus the offsets of the active states (just the base when disabled). */
	static float TargetFieldOfView(float BaseFieldOfView, const TMap<FGameplayTag, FCameraStateEffect>& Effects,
		const FGameplayTagContainer& ActiveStates, bool bEffectsEnabled);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	TWeakObjectPtr<UCameraComponent> Camera;
	float BaseFieldOfView = 90.f;
};
