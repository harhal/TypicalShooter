// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "InteractionComponent.h"
#include "GameFramework/Actor.h"
#include "StructUtils/InstancedStruct.h"
#include "UI/ItemsContainer/ItemsContainer_Model.h"
#include "ItemsContainer.generated.h"

struct FGameplayTagContainer;
class APersonalContents;
class APlayerController;
class UInventoryComponent;
class ULootTable;
class USphereComponent;

UCLASS()
class TYPICALSHOOTER_API AItemsContainer : public AActor, public IPlayerInteractive, public IItemsContainer_Model
{
	GENERATED_BODY()

public:
	AItemsContainer(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// IItemsContainer_Model, forwarded to InventoryComponent
	virtual TArray<TPair<UInventoryItem*, FHhAxialCoord>> GetPlacedItems() const override;
	virtual FItemAddedDelegate& GetItemAddedDelegate() override;
	virtual FItemRemovedDelegate& GetItemRemovedDelegate() override;
	virtual FItemMovedDelegate& GetItemMovedDelegate() override;
	virtual int32 GetGridRadius() const override;
	virtual int32 GetMaxGridRadius() const override;
	virtual FSimpleMulticastDelegate* GetGridRadiusChangedDelegate() override;
	virtual void RequestTransferItem(UInventoryItem* Item, const TScriptInterface<IItemsContainer_Model>& Target, const FHhAxialCoord& Location) override;

	// IPlayerInteractive
	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Open; }
	virtual FText GetInteractionName_Implementation() const override;

	/** The rarity and the level of the loot (LootGeneration R14). */
	virtual FInteractionDetail GetInteractionDetail_Implementation() const override;

	/** Name in the interaction list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Interaction")
	FText DisplayName;

	/** Server-side check for item transfers: Accessor stands close enough to use this container. */
	bool CanBeAccessedBy(const AActor* Accessor) const;

	/** With a loot table every player finds contents of their own (LootGeneration R16), otherwise all share InventoryComponent. */
	bool HasPersonalContents() const { return LootTable != nullptr; }

	/** Server: what Player finds inside; personal contents are rolled at the first opening. */
	UInventoryComponent* OpenFor(APlayerController& Player);

	/** The shared inventory, or Player's own one; null until it is opened (on a client: until it arrives). */
	UInventoryComponent* GetInventoryFor(const APlayerController* Player) const;

	/** Player's machine: Contents came from the server. */
	void AddPersonalContents(APersonalContents& Contents);

	/** Extra distance (beyond the interaction sphere) tolerated by CanBeAccessedBy, covers the player interaction reach and latency. */
	UPROPERTY(EditAnywhere, Category = "Inventory")
	float AccessRangeTolerance = 0.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	virtual void Tick(float DeltaTime) override;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	USphereComponent* SphereCollision;
	
	UPROPERTY(BlueprintReadOnly, EditAnywhere)
	UInventoryComponent* InventoryComponent;

	/** Hand-made items; only the server reads them. */
	UPROPERTY(EditAnywhere, meta = (BaseStruct = "/Script/TypicalShooter.InventoryItemManifest"))
	TArray<FInstancedStruct> ItemsManifest;

	/** Random items after those of ItemsManifest (LootGeneration R9), every player gets their own set; none = only ItemsManifest,
	 *  shared by all. */
	UPROPERTY(EditAnywhere, Category = "Loot")
	TObjectPtr<const ULootTable> LootTable;

	UPROPERTY(EditAnywhere, Replicated, Category = "Loot", meta = (ClampMin = 1, ClampMax = 100))
	int32 LootLevel = 1;

	/** 0 = a new random seed every time. */
	UPROPERTY(EditAnywhere, Category = "Loot")
	int32 LootSeed = 0;

	/** Every loot item gets this entry of the table's rarities (clamped; a reward quality); -1 = picked by weight. */
	UPROPERTY(EditAnywhere, Replicated, Category = "Loot", meta = (ClampMin = -1))
	int32 LootRarity = INDEX_NONE;

private:
	void PlaceManifestItems(UInventoryComponent& Inventory) const;
	void PlaceLootItems(UInventoryComponent& Inventory, int32 Seed, const FGameplayTagContainer& ClosedRoles) const;

	/** LootSeed, or the one picked when the game began. */
	int32 RolledSeed = 0;

	/** Server: of every player who opened it; a client has only its own. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<APersonalContents>> PersonalContents;
};
