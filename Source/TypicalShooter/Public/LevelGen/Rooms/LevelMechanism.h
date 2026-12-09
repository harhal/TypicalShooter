// A mechanism of a layered level (LevelRooms R12): a small container that is active while it holds its resource
// (souls / charged batteries). Opens a mechanism door or helps launch a bonus elevator (the builder wires that).

#pragma once

#include "CoreMinimal.h"
#include "ItemsContainer.h"
#include "PowerGrid/PowerGridFragment.h"
#include "LevelMechanism.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UStateIndicatorComponent;
class ALevelMechanism;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLevelMechanismChanged, ALevelMechanism*);

UCLASS()
class TYPICALSHOOTER_API ALevelMechanism : public AItemsContainer
{
	GENERATED_BODY()

public:
	ALevelMechanism(const FObjectInitializer& ObjectInitializer);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** What it takes: souls or charged batteries. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	EPowerSourceRefill Resource = EPowerSourceRefill::Soul;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism", meta = (ClampMin = 1))
	int32 ResourceCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	TSoftObjectPtr<UMaterialInterface> InactiveMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	TSoftObjectPtr<UMaterialInterface> ActiveMaterial;

	UFUNCTION(BlueprintPure, Category = "Mechanism")
	bool IsActive() const { return bActive; }

	/** Server: whenever IsActive changes. */
	FOnLevelMechanismChanged& GetActiveChangedDelegate() { return ActiveChanged; }

	/** Lamp row over the body (StateIndicators R6). */
	UStateIndicatorComponent* GetIndicator() const { return Lamps; }

	/** Server: re-checks the contents (also done on every layout change of the inventory). */
	void Refresh();

	/** "Mechanism · needs a soul" / "Mechanism · active". */
	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Insert; }
	virtual FText GetInteractionName_Implementation() const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_Active();
	void UpdateBody();

	UPROPERTY(VisibleAnywhere, Category = "Mechanism")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Mechanism")
	TObjectPtr<UStateIndicatorComponent> Lamps;

	UPROPERTY(ReplicatedUsing = OnRep_Active)
	bool bActive = false;

	FOnLevelMechanismChanged ActiveChanged;
};
