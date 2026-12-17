// Puts the C++ inventory screen (UInventoryScreenWidget) into BP_HUD instead of the old panels and removes the player
// controller blueprint's nodes that showed and hid them (InventoryUI R-S1): -run=ApplyInventoryScreen. Running it again
// changes nothing.

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "ApplyInventoryScreenCommandlet.generated.h"

UCLASS()
class UApplyInventoryScreenCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
