// A trigger of an arena puzzle (ArenaPuzzles R2): disguised as decor, counted once by its own action (shot, destruction,
// interaction) while it can be used, back to its starting state on reset. Counted = it powers its puzzle (TileStates R8);
// server-authoritative, its state component replicates.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelThemeColors.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "ArenaPuzzleTrigger.generated.h"

class ULevelStateComponent;
class UMaterialInterface;
class UStaticMeshComponent;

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

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	bool IsCounted() const;

	/** Server: back to the starting state (ArenaPuzzles R2, R6). */
	void ResetTrigger();

	UStaticMeshComponent* GetBody() const { return Body; }

	/** Before FinishSpawning: the idle look takes the colours of the arena's theme, to pass for its decor (R2). */
	void SetTint(const FLevelThemeColors& Theme);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TSoftObjectPtr<UMaterialInterface> IdleMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TSoftObjectPtr<UMaterialInterface> CountedMaterial;

protected:
	virtual void BeginPlay() override;

	/** Server: counts the trigger if it can be used and is not counted yet; false if it did not count. */
	bool MarkCounted();

	/** Server, on reset: restore what the trigger's action changed. */
	virtual void OnReset() {}

	/** Body look for the counted state (also on clients). */
	virtual void UpdateLook();

	/** The body, Size in cm, standing on the actor's origin (the floor of its wall spot). */
	void SetBodySize(const FVector& Size);

	UPROPERTY(VisibleAnywhere, Category = "Puzzle")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Puzzle")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "State")
	TObjectPtr<ULevelStateComponent> States;

	EArenaTriggerKind Kind = EArenaTriggerKind::Button;

private:
	/** The idle look's theme colours (M_LevelTheme parameters); defaults = the material's. */
	UPROPERTY(Replicated)
	bool bTinted = false;

	UPROPERTY(Replicated)
	FLinearColor TintBase = FLinearColor::Gray;

	UPROPERTY(Replicated)
	FLinearColor TintAccent = FLinearColor::White;
};
