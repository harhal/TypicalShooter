// The numbers of a driven office worker's walk (TieParasite R5).

#pragma once

#include "CoreMinimal.h"
#include "OfficeWorkerGait.generated.h"

/** How a driven worker walks; set by who drives it. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FOfficeWorkerGait
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait", meta = (ClampMin = "0", Units = "CentimetersPerSecond"))
	float Speed = 0.f;

	/** Degrees per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait", meta = (ClampMin = "0"))
	float TurnSpeed = 0.f;

	/** It stops this close to its goal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait", meta = (ClampMin = "0", Units = "cm"))
	float StopWithin = 0.f;

	/** It gets over steps this high, and down from them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait", meta = (ClampMin = "0", Units = "cm"))
	float StepHeight = 0.f;

	/** The goal moves: the way is looked for again this often. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait", meta = (ClampMin = "0", Units = "s"))
	float RepathTime = 0.f;

	bool IsSet() const { return Speed > 0.f && TurnSpeed > 0.f && StepHeight > 0.f && RepathTime > 0.f; }
};
