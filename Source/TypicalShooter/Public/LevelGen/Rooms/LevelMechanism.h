// A mechanism of a layered level (LevelRooms R12): a small container that powers its targets (a door, a puzzle) while it
// holds its resource (souls / charged batteries), whatever its own state (TileStates R1a, R8). What it looks like is its
// blueprint's (BP_GreyRoom_Mechanism), with queries and events on every machine (NoConstantsInCode R7d); the lock and the
// check of what lies inside stay here.

#pragma once

#include "CoreMinimal.h"
#include "ItemsContainer.h"
#include "LevelGen/States/TileState.h"
#include "PowerGrid/PowerGridFragment.h"
#include "LevelMechanism.generated.h"

class ULevelStateComponent;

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

	/** Name while it waits for its element; {0} = DisplayName. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	FText NeedsNameFormat;

	/** Name while it powers; {0} = DisplayName. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mechanism")
	FText PoweringNameFormat;

	/** The resource is inside. */
	UFUNCTION(BlueprintPure, Category = "Mechanism")
	bool IsPowering() const;

	UFUNCTION(BlueprintPure, Category = "Mechanism")
	ETileState GetTileState() const;

	/** Every machine: its element was put in or taken out. bInstant: the mechanism just appeared, show it so without an animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Mechanism")
	void OnPoweringChanged(bool bNowPowering, bool bInstant);

	/** Every machine: ready, sealed, without power or broken now. */
	UFUNCTION(BlueprintNativeEvent, Category = "Mechanism")
	void OnTileStateChanged(ETileState NewState, bool bInstant);

	/** Its state and power links (TileStates R8): it powers its targets while the resource is inside, whatever its state. */
	ULevelStateComponent* GetStates() const { return States; }

	/** Server: its element is inside from the start (TileStates R27), locked or not. */
	void InsertElement();

	/** Server: re-checks the contents (also done on every layout change of the inventory). */
	void Refresh();

	/** "Mechanism · needs a soul" / "· powering", or why it cannot be used: "· no power" / "· sealed" / "· broken". */
	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Insert; }
	virtual FText GetInteractionName_Implementation() const override;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	/** The element can be put in and taken out only while the mechanism can be used (TileStates R9b). */
	void UpdateLock();
	/** The state lamps of its blueprint. */
	void UpdateLamps();
	void OnStateChanged();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mechanism", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ULevelStateComponent> States;
};
