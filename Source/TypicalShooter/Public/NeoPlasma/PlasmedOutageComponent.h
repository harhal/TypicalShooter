// NeoPlasma on the owner disables a part of its inventory (IchorAndBomb R21-R23): with the status a random spot of cells stops working,
// with its end they all work again. Prolonging the status picks no other spot. The server decides, the inventory replicates it.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "PlasmedOutageComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UPlasmedOutageComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPlasmedOutageComponent();

protected:
	virtual void BeginPlay() override;

private:
	void HandleStatus(const FGameplayTag Tag, int32 Count);
};
