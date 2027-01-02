// Remembers what a dead enemy told its blueprint (UEnemyDeathComponent::OnDown).

#pragma once

#include "UObject/Object.h"
#include "TestBodyDownListener.generated.h"

UCLASS(NotBlueprintable, HideDropdown)
class TYPICALSHOOTER_API UTestBodyDownListener : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 Falls = 0;

	UFUNCTION()
	void HandleFall() { ++Falls; }

	UFUNCTION()
	void HandleDown(const bool bInstant) { (bInstant ? Done : JustNow)++; }

	/** Told that it has been down for long. */
	int32 Done = 0;

	/** Told that it has just come down. */
	int32 JustNow = 0;
};
