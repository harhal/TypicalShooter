// What a recycling station makes of a robot's cargo (ServiceRobots R1, R3): pure rules, no world.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "RecyclingRules.generated.h"

class UItemDefinition;

/** So many units of one kind of cargo. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FCargoUnits
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo", meta = (Categories = "Cargo"))
	FGameplayTag Kind;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cargo", meta = (ClampMin = "0"))
	float Amount = 0.f;
};

/** A kind of cargo becomes this item. */
USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FRecyclingOutput
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling", meta = (Categories = "Cargo"))
	FGameplayTag Cargo;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling")
	TObjectPtr<const UItemDefinition> Item;

	/** Items made of a unit of cargo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recycling", meta = (ClampMin = "0"))
	float ItemsPerUnit = 0.f;
};

namespace Recycling
{
	struct FMade
	{
		const UItemDefinition* Item = nullptr;
		int32 Count = 0;
	};

	/** Adds Amount of Kind to what is there. */
	TYPICALSHOOTER_API void Merge(TArray<FCargoUnits>& Cargo, const FGameplayTag& Kind, float Amount);

	/** What a tank of cells of one unit shows in its Cell, from 0: the kind that lies at its bottom; none: it is empty. */
	TYPICALSHOOTER_API FGameplayTag GetKindInCell(TConstArrayView<FCargoUnits> Cargo, int32 Cell);

	/** Something in Cargo has an output. */
	TYPICALSHOOTER_API bool CanProcess(TConstArrayView<FCargoUnits> Cargo, TConstArrayView<FRecyclingOutput> Outputs);

	/** Whole items out of Cargo; what was not enough for one stays in Cargo, what has no output is gone. */
	TYPICALSHOOTER_API TArray<FMade> Process(TArray<FCargoUnits>& Cargo, TConstArrayView<FRecyclingOutput> Outputs);
}
