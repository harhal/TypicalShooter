// The rebirth of the item in the rebirth slot (ItemUpgrades R25): a hit that would kill the owner leaves the item's share of the
// health instead. Once a level, whatever item is in the slot; the next level (URunSession) brings it back. Server only.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RebirthComponent.generated.h"

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API URebirthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URebirthComponent();

protected:
	virtual void BeginPlay() override;

private:
	/** The health the owner goes on with, 0 = dies. */
	float TryRebirth();
	void Restore() { bUsed = false; }
	/** What the item in the slot gives now, 0 without one. */
	float GetRebirthHealth() const;

	bool bUsed = false;
};
