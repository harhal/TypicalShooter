// A ready item made by hand in the editor (RemoveGenerators R5): its manifest is what the game copies into an
// inventory. Lives in /Game/Items/Definitions/<Tier|Common>/... (Docs/ContentLayout.md); the game finds the ones it
// hands out itself through UGameItemSettings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InventoryItemManifest.h"
#include "ItemDefinition.generated.h"

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UItemDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FInventoryItemManifest Manifest;
};
