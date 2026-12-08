// A trigger of an arena puzzle (ArenaPuzzles R2): disguised as decor, counted once by its own action (shot, destruction,
// interaction) while armed, back to its starting state on reset. Server-authoritative, the counted state replicates.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/LevelVisualTheme.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"
#include "ArenaPuzzleTrigger.generated.h"

class AArenaPuzzleTrigger;
class UMaterialInterface;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnArenaTriggerCounted, AArenaPuzzleTrigger*);

UCLASS(Abstract)
class TYPICALSHOOTER_API AArenaPuzzleTrigger : public AActor
{
	GENERATED_BODY()

public:
	AArenaPuzzleTrigger();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	EArenaTriggerKind GetKind() const { return Kind; }

	/** Server: only an armed trigger counts (ArenaPuzzles R5: after the arena is cleared). */
	void SetArmed(bool bInArmed) { bArmed = bInArmed; }
	bool IsArmed() const { return bArmed; }

	UFUNCTION(BlueprintPure, Category = "Puzzle")
	bool IsCounted() const { return bCounted; }

	/** Server: back to the starting state (ArenaPuzzles R2, R6). */
	void ResetTrigger();

	/** Server: fired once when the trigger gets counted. */
	FOnArenaTriggerCounted& GetCountedDelegate() { return Counted; }

	UStaticMeshComponent* GetBody() const { return Body; }

	/** Before FinishSpawning: the idle look takes the colours of the arena's theme, to pass for its decor (R2). */
	void SetTint(const FLevelVisualTheme& Theme);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TSoftObjectPtr<UMaterialInterface> IdleMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle")
	TSoftObjectPtr<UMaterialInterface> CountedMaterial;

protected:
	virtual void BeginPlay() override;

	/** Server: counts the trigger if armed and not counted yet; false if it did not count. */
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

	EArenaTriggerKind Kind = EArenaTriggerKind::Button;

private:
	UFUNCTION()
	void OnRep_Counted();

	UPROPERTY(ReplicatedUsing = OnRep_Counted)
	bool bCounted = false;

	/** The idle look's theme colours (M_LevelTheme parameters); defaults = the material's. */
	UPROPERTY(Replicated)
	bool bTinted = false;

	UPROPERTY(Replicated)
	FLinearColor TintBase = FLinearColor::Gray;

	UPROPERTY(Replicated)
	FLinearColor TintAccent = FLinearColor::White;

	bool bArmed = false;

	FOnArenaTriggerCounted Counted;
};
