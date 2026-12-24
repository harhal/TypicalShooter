// Points any tile prefab may carry (LevelGenerationRules B4): where a reward container / shop offer stands and where
// wave enemies appear. The transform is the point, +X the way it faces.

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "LevelGen/LevelReward.h"
#include "LevelTilePointComponents.generated.h"

class UArrowComponent;
class ULevelPowerLampsComponent;
class ULevelStateComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLevelRewardActivated, AItemsContainer*, Container);

UCLASS(Abstract)
class TYPICALSHOOTER_API ULevelTilePointComponent : public USceneComponent
{
	GENERATED_BODY()

protected:
	virtual void OnRegister() override;
	virtual FColor GetArrowColor() const { return FColor::White; }

private:
#if WITH_EDITORONLY_DATA
	/** Shows the point in editor viewports. */
	UPROPERTY(Transient)
	TObjectPtr<UArrowComponent> Arrow;
#endif
};

/**
 * A reward or a shop offer stands here (a podium, an altar, a counter). A reward waits until its event
 * (a won fight, a solved puzzle) activates the point; how the container is given out is the point's own.
 */
UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelRewardPointComponent : public ULevelTilePointComponent
{
	GENERATED_BODY()

public:
	/** The container it gives out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward")
	TSoftClassPtr<AItemsContainer> ContainerClass;

	/** Where the power lasers end over the point: about the container's middle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (Units = "cm"))
	float LinkHeight = 0.f;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

	/** Server: gives the reward out, once; later calls return the same container. nullptr without a container class. */
	virtual AItemsContainer* ActivateReward(const FLevelRewardSettings& Settings);

	bool IsActivated() const { return bActivated; }

	/** The point's state: awaits the power of its event (TileStates R24). Made on first use, server only: tiles do not replicate. */
	ULevelStateComponent& GetStates();

	/** The power lamps of its tile standing for it: a core has several points, each takes the nearest row; null without any. */
	ULevelPowerLampsComponent* FindPowerLamps() const;
	AItemsContainer* GetContainer() const { return Container; }

	/** Server: after Activate, for the prefab's own effects. */
	UPROPERTY(BlueprintAssignable, Category = "Reward")
	FOnLevelRewardActivated OnActivated;

protected:
	virtual FColor GetArrowColor() const override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AItemsContainer> Container;

	UPROPERTY(Transient)
	TObjectPtr<ULevelStateComponent> States;

	bool bActivated = false;
};

/** Wave enemies appear here (a hatch, a portal). */
UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelSpawnPointComponent : public ULevelTilePointComponent
{
	GENERATED_BODY()

protected:
	virtual FColor GetArrowColor() const override;
};
