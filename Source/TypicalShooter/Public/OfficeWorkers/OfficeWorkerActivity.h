// What an office worker is busy with (OfficeWorkers R12). A new activity is a new asset, no code.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "OfficeWorkerActivity.generated.h"

class UAnimSequenceBase;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UOfficeWorkerActivity : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The looped clip of the body; the animation blueprint plays it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Activity")
	TObjectPtr<UAnimSequenceBase> Clip;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
