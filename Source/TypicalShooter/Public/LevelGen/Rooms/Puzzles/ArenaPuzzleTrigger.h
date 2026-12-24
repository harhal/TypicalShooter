// A trigger of an arena puzzle (ArenaPuzzles R2): counted once by its own action (shot, destruction, interaction) while it
// can be used, back to its starting state on reset. Counted = it powers its puzzle (TileStates R8); server-authoritative,
// its state component replicates. What it looks like is its blueprint's (BP_PuzzleTrigger_*), disguised as decor.
// The blueprint's API (NoConstantsInCode R7c): RequestCount on the server, queries, and events on every machine.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "LevelGen/States/TileState.h"
#include "ArenaPuzzleTrigger.generated.h"

class ULevelStateComponent;

UCLASS(Abstract)
class TYPICALSHOOTER_API AArenaPuzzleTrigger : public AActor
{
	GENERATED_BODY()

public:
	AArenaPuzzleTrigger();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	EArenaTriggerKind GetKind() const { return Kind; }

	/** Its state and power links (TileStates R8, R9g): it counts only while it can be used and powers once counted. */
	ULevelStateComponent* GetStates() const { return States; }

	/** Counts it; false if it may not be used now. True for a counted one. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Puzzle")
	bool RequestCount();

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	bool IsCounted() const;

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	ETileState GetTileState() const;

	/** The colours of the arena's theme, to pass for its decor (R2); none set = the material's own. */
	UFUNCTION(BlueprintPure, Category = "Puzzle")
	const FLevelThemeColors& GetTint() const { return Tint; }

	/** Server: the player did what the trigger waits for (pressed it, used up its durability). By default it counts. */
	UFUNCTION(BlueprintNativeEvent, BlueprintAuthorityOnly, Category = "Puzzle")
	void OnUsed();

	/** Every machine: counted or reset. bInstant: the trigger just appeared, show it so without an animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Puzzle")
	void OnCountedChanged(bool bNowCounted, bool bInstant);

	/** Every machine: ready, sealed or without power now. */
	UFUNCTION(BlueprintNativeEvent, Category = "Puzzle")
	void OnTileStateChanged(ETileState NewState, bool bInstant);

	/** Server: back to the starting state (ArenaPuzzles R2, R6). */
	void ResetTrigger();

	/** Server, before FinishSpawning. */
	void SetTint(const FLevelThemeColors& Theme) { Tint = Theme; }

protected:
	virtual void BeginPlay() override;

	/** Server, on reset: restore what the trigger's action changed. */
	virtual void OnReset() {}

	UPROPERTY(VisibleAnywhere, Category = "Puzzle")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	TObjectPtr<ULevelStateComponent> States;

	EArenaTriggerKind Kind = EArenaTriggerKind::Button;

private:
	UPROPERTY(Replicated)
	FLevelThemeColors Tint;
};
