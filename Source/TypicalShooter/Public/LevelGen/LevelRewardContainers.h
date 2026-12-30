// Which containers stand at which places of a level (LootGeneration R12, R13): a container's blueprint is its kind - look, name
// and loot table. Shared by the biomes that name the asset.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "LevelRewardContainers.generated.h"

class AItemsContainer;

UENUM()
enum class ELevelRewardPlace : uint8
{
	BigArena,
	SmallArena,
	/** A bonus reward of any arena. */
	Upgraded,
	RewardRoom,
	Boss,
	Count UMETA(Hidden),
};

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FLevelContainerEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containers")
	TSoftClassPtr<AItemsContainer> Container;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containers", meta = (ClampMin = 0))
	float Weight = 1.f;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API ULevelRewardContainers : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containers")
	TArray<FLevelContainerEntry> BigArena;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containers")
	TArray<FLevelContainerEntry> SmallArena;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containers")
	TArray<FLevelContainerEntry> Upgraded;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containers")
	TArray<FLevelContainerEntry> RewardRoom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Containers")
	TArray<FLevelContainerEntry> Boss;

	const TArray<FLevelContainerEntry>& GetContainers(ELevelRewardPlace Place) const;

	/** By weight; the same seed always gives the same container. Null if the place has none. */
	TSoftClassPtr<AItemsContainer> PickContainer(ELevelRewardPlace Place, int32 Seed) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
