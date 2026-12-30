// The jump of the item in the jump slot (ItemUpgrades R24): its owner has the item's number of jumps and their speed; what the item
// lacks stays the character's own. The number of jumps is set on every machine, as the movement predicts it; the speed comes from
// the server. The ability itself: USlotAbilityComponent.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ItemJumpComponent.generated.h"

class ACharacter;
class UItemBuildComponent;
struct FItemBuildValues;

UCLASS(ClassGroup = (Movement), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UItemJumpComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UItemJumpComponent();

protected:
	virtual void OnRegister() override;
	virtual void OnUnregister() override;

private:
	void HandleBuildsChanged(UItemBuildComponent* ChangedBuilds) { Update(); }
	void Update();
	/** Server. */
	void UpdateSpeed(const ACharacter& Character, const FItemBuildValues* Values) const;

	TWeakObjectPtr<UItemBuildComponent> Builds;
	FDelegateHandle BuildsChangedHandle;
};
