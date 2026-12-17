// A mechanism of a layered level (LevelRooms R12): a small container that powers its targets (a door, a puzzle) while it
// holds its resource (souls / charged batteries), whatever its own state (TileStates R1a, R8).

#pragma once

#include "CoreMinimal.h"
#include "ItemsContainer.h"
#include "PowerGrid/PowerGridFragment.h"
#include "LevelMechanism.generated.h"

class ULevelPowerLampsComponent;
class ULevelStateComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class UStateIndicatorComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelMechanism : public AItemsContainer
{
	GENERATED_BODY()

public:
	ALevelMechanism(const FObjectInitializer& ObjectInitializer);

	/** What it takes: souls or charged batteries. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	EPowerSourceRefill Resource = EPowerSourceRefill::Soul;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism", meta = (ClampMin = 1))
	int32 ResourceCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	TSoftObjectPtr<UMaterialInterface> IdleMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	TSoftObjectPtr<UMaterialInterface> PoweringMaterial;

	/** The resource is inside. */
	UFUNCTION(BlueprintPure, Category = "Mechanism")
	bool IsPowering() const;

	/** Its state and power links (TileStates R8): it powers its targets while the resource is inside, whatever its state. */
	ULevelStateComponent* GetStates() const { return States; }

	/** What powers the mechanism itself (TileStates R38b), above its state lamps. */
	ULevelPowerLampsComponent* GetPowerLamps() const { return PowerLamps; }

	/** Lamp row over the body (StateIndicators R6). */
	UStateIndicatorComponent* GetIndicator() const { return Lamps; }

	/** Server: its element is inside from the start (TileStates R27), locked or not. */
	void InsertElement();

	/** Server: re-checks the contents (also done on every layout change of the inventory). */
	void Refresh();

	/** "Mechanism · needs a soul" / "· powering", or why it cannot be used: "· no power" / "· sealed" / "· broken". */
	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Insert; }
	virtual FText GetInteractionName_Implementation() const override;

protected:
	virtual void BeginPlay() override;

private:
	/** The element can be put in and taken out only while the mechanism can be used (TileStates R9b). */
	void UpdateLock();
	void UpdateBody();

	UPROPERTY(VisibleAnywhere, Category = "Mechanism")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Mechanism")
	TObjectPtr<ULevelStateComponent> States;

	UPROPERTY(VisibleAnywhere, Category = "Mechanism")
	TObjectPtr<ULevelPowerLampsComponent> PowerLamps;

	UPROPERTY(VisibleAnywhere, Category = "Mechanism")
	TObjectPtr<UStateIndicatorComponent> Lamps;

};
