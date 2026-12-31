// Shows on its owner's body, on every machine, that it is plasmed (IchorAndBomb R19): a glowing overlay while the tag holds.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "PlasmedLookComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPlasmedLookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlasmedLookComponent();

protected:
	virtual void BeginPlay() override;

private:
	void HandleStatus(const FGameplayTag Tag, int32 Count) { Show(Count > 0); }
	void Show(bool bPlasmed) const;
};
