// A player controller's spectating after its pawn died in a run (GameLoop R13): the camera follows a player still
// alive; the interaction target keys (wheel / D-pad up / down) step to the next one. The server picks, the view
// target replicates to the owning client.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RunSpectatorComponent.generated.h"

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API URunSpectatorComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URunSpectatorComponent();

	/** Any machine: steps the watched player (asks the server from a client). */
	void RequestStep(int32 Step);

	/** Server: watches the alive player Step places after the current one (0: keep it while it is alive). */
	void Watch(int32 Step);

	/** The own pawn is dead: spectating is on. */
	bool IsSpectating() const;

	static URunSpectatorComponent* Find(const AActor* Controller);

private:
	UFUNCTION(Server, Reliable)
	void ServerStep(int32 Step);
};
