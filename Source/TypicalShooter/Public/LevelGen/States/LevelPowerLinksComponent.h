// Shows the local player what the selected mechanism powers (TileStates R36-R38a): a laser from it to each of its targets,
// in any state. Sits on the player controller.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LevelPowerLinksComponent.generated.h"

class ALevelPowerBeam;

UCLASS()
class TYPICALSHOOTER_API ULevelPowerLinksComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULevelPowerLinksComponent();

	/** Call every frame with the selected interaction target; anything but a mechanism shows nothing. */
	void ShowLinksOf(const AActor* Selected);

	const TArray<TObjectPtr<ALevelPowerBeam>>& GetBeams() const { return Beams; }

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SetBeamCount(int32 Count);

	/** One per shown link. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ALevelPowerBeam>> Beams;
};
