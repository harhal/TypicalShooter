// Leaving the shift (GameLoop R16): in a run a living player may give up (pause menu -> Clock out, confirmed there).
// ClockOut asks the server to kill the own pawn: a surrender counts as a death. Lives on the player controller.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurrenderComponent.generated.h"

class UPlayerLifeComponent;

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API USurrenderComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurrenderComponent();

	/** The own pawn is alive in a run. */
	bool CanSurrender() const;
	/** Leaves the shift (through the server on a client); ignored when CanSurrender is false. */
	void ClockOut();

	static USurrenderComponent* Find(const AActor* Controller);

private:
	UFUNCTION(Server, Reliable)
	void ServerSurrender();

	void Surrender() const;
	UPlayerLifeComponent* FindOwnLife() const;
};
