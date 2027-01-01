// The end of an office worker who came for a fight (TieParasite R9b): after a time or when told they are gone, and a sign lights up in
// their place. Who brought the worker puts this component on them on the server; the worker knows nothing of it.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "Materialization/MaterializationComponent.h"
#include "Templates/SubclassOf.h"
#include "OfficeWorkerLayOffComponent.generated.h"

class ALaidOffSign;
class AOfficeWorker;

UCLASS()
class TYPICALSHOOTER_API UOfficeWorkerLayOffComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static UOfficeWorkerLayOffComponent& PutOn(AOfficeWorker& Worker, TSubclassOf<ALaidOffSign> SignClass);

	/** Server. */
	void LayOffIn(float Seconds);

	/** Server: now, or once they have appeared; they vanish in the circle. */
	void LayOff();

	/** Server: they are about to vanish, whoever sits on them gets off. */
	FSimpleMulticastDelegate Leaving;

private:
	UFUNCTION()
	void HandleAppeared(EMaterializationPass Pass);

	UPROPERTY()
	TSubclassOf<ALaidOffSign> Sign;

	FTimerHandle Timer;
};
