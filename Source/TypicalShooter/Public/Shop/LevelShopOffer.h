// A shop offer (LevelStructures R9, R10): a small container; junk on the full price put into it turns into the goods,
// once. Afterwards it is a plain container.

#pragma once

#include "CoreMinimal.h"
#include "ItemsContainer.h"
#include "Shop/JunkPrice.h"
#include "LevelShopOffer.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UStateIndicatorComponent;
class ULevelStateComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelShopOffer : public AItemsContainer
{
	GENERATED_BODY()

public:
	ALevelShopOffer(const FObjectInitializer& ObjectInitializer);

	virtual void PostInitializeComponents() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server, before FinishSpawning. */
	void SetOffer(const FInventoryItemManifest& InGoods, const TArray<FJunkAmount>& InPrice);

	const TArray<FJunkAmount>& GetPrice() const { return Price; }
	/** Server: what it sells. */
	const FInventoryItemManifest& GetGoods() const { return Goods; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TSoftObjectPtr<UMaterialInterface> OfferMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TSoftObjectPtr<UMaterialInterface> SoldMaterial;

	UFUNCTION(BlueprintPure, Category = "Shop")
	bool IsSold() const;

	/** Awaits power until the price is paid, then ready for good (TileStates R23). */
	ULevelStateComponent* GetStates() const { return States; }

	/** Lamp row over the body (StateIndicators R6). */
	UStateIndicatorComponent* GetIndicator() const { return Lamps; }

	/** "Shop · Soul for 2 Scrap + 1 Sulfur" / "Shop · Soul · sold". */
	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Trade; }
	virtual FText GetInteractionName_Implementation() const override;

	/** The goods, the price with how much of it lies inside, and how to trade (LevelStructures D2, D3). */
	virtual FItemsContainerCaption GetCaption() const override;
	virtual FSimpleMulticastDelegate* GetCaptionChangedDelegate() override { return &CaptionChanged; }

protected:
	virtual void BeginPlay() override;

private:
	/** Server: takes the price and puts the goods once the junk inside pays it. */
	void TrySell();

	void UpdateBody();

	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UStateIndicatorComponent> Lamps;

	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<ULevelStateComponent> States;

	FInventoryItemManifest Goods;

	UPROPERTY(Replicated)
	TArray<FJunkAmount> Price;

	UPROPERTY(Replicated)
	FText GoodsName;

	FSimpleMulticastDelegate CaptionChanged;
};
