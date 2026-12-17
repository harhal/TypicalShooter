// Puzzle trigger counted by interaction (E / X) (ArenaPuzzles R2).

#pragma once

#include "CoreMinimal.h"
#include "InteractionComponent.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "ArenaButtonTrigger.generated.h"

class USphereComponent;

UCLASS()
class TYPICALSHOOTER_API AArenaButtonTrigger : public AArenaPuzzleTrigger, public IPlayerInteractive
{
	GENERATED_BODY()

public:
	AArenaButtonTrigger();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	FText DisplayName = NSLOCTEXT("TypicalShooter", "ArenaButtonName", "Button");

	virtual EInteractionType GetInteractionType_Implementation() const override { return EInteractionType::Press; }
	/** Server: counts the button if it can be used. */
	virtual void Interact_Implementation(EInteractionType InteractionType) override;
	/** "Button" / "Button · pressed" / "Button · no power". */
	virtual FText GetInteractionName_Implementation() const override;

private:
	/** Reach of the interaction (PlayerInteraction channel). */
	UPROPERTY(VisibleAnywhere, Category = "Puzzle")
	TObjectPtr<USphereComponent> InteractionSphere;
};
