// A shop offer (LevelStructures R9, R10): a small container; junk on the full price put into it turns into the goods,
// once. Afterwards it is a plain container. What it looks like and its texts are its blueprint's (BP_GreyRoom_ShopOffer,
// NoConstantsInCode R7f); taking the price and handing out the goods stay here.

#pragma once

#include "CoreMinimal.h"
#include "InventoryItemManifest.h"
#include "ItemsContainer.h"
#include "LevelGen/States/TileState.h"
#include "Shop/JunkPrice.h"
#include "LevelShopOffer.generated.h"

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

	/** Name in the interaction list; {0} = DisplayName, {1} = the goods, {2} = the price. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText OfferNameFormat;

	/** The same once sold; {0} = DisplayName, {1} = the goods. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText SoldNameFormat;

	/** Over its open grid; {0} = the price with how much of it lies inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText PriceDetailFormat;

	/** How to trade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText PriceHint;

	/** Over its open grid once sold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText SoldDetail;

	/** What to do once sold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText SoldHint;

	/** Goods without a name of their own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText UnnamedGoods;

	UFUNCTION(BlueprintPure, Category = "Shop")
	bool IsSold() const;

	UFUNCTION(BlueprintPure, Category = "Shop")
	FText GetGoodsName() const { return GoodsName; }

	UFUNCTION(BlueprintPure, Category = "Shop")
	ETileState GetTileState() const;

	/** Every machine: the price was paid, the goods lie inside. bInstant: it was sold before it appeared here. */
	UFUNCTION(BlueprintNativeEvent, Category = "Shop")
	void OnSold(bool bInstant);

	/** Every machine: ready (sold) or without power (not paid) now. */
	UFUNCTION(BlueprintNativeEvent, Category = "Shop")
	void OnTileStateChanged(ETileState NewState, bool bInstant);

	/** Awaits power until the price is paid, then ready for good (TileStates R23). */
	ULevelStateComponent* GetStates() const { return States; }

	/** "Shop · Soul for 2 Chrome + 1 Sulfur" / "Shop · Soul · sold". */
	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Trade; }
	virtual FText GetInteractionName_Implementation() const override;

	/** The goods, the price with how much of it lies inside, and how to trade (LevelStructures D2, D3). */
	virtual FItemsContainerCaption GetCaption() const override;
	virtual FSimpleMulticastDelegate* GetCaptionChangedDelegate() override { return &CaptionChanged; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	/** Server: takes the price and puts the goods once the junk inside pays it. */
	void TrySell();

	void OnStateChanged();
	/** The state lamps of its blueprint. */
	void UpdateLamps();
	TArray<UInventoryItem*> GetItems() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Shop", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULevelStateComponent> States;

	FInventoryItemManifest Goods;

	UPROPERTY(Replicated)
	TArray<FJunkAmount> Price;

	UPROPERTY(Replicated)
	FText GoodsName;

	FSimpleMulticastDelegate CaptionChanged;
};
