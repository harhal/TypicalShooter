// A door between two blocks of a layered level (LevelRooms R7), one tile with the frame around it (TileActor R15): its state,
// the level's rules and replication. What it looks
// like, when it opens and how is its blueprint's (BP_GreyRoom_Door). Shut in every tile state but Ready (TileStates R6). Its
// role in the plan (ELevelDoorState) only sets its initial state and settings. The server decides whether it is open.
// The blueprint's API (NoConstantsInCode R7a): RequestOpen / RequestClose / BreakThrough on the server, queries, and events
// on every machine. The commands keep the level's rules: a door that may not open stays shut, nobody is shut in a doorway.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelGen/States/TileState.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelDoor.generated.h"

class UBoxComponent;
class ULevelPowerLampsComponent;
class ULevelStateComponent;
class USphereComponent;
class UStateIndicatorComponent;
class ULevelRoomStyle;
class ULevelTheme;

UCLASS()
class TYPICALSHOOTER_API ALevelDoor : public ALevelTileActor
{
	GENERATED_BODY()

public:
	ALevelDoor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Opens; false if it may not (CanOpen). True for an open one. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Door")
	bool RequestOpen();

	/** Closes; false while somebody stands in the doorway or the level holds it open. True for a shut one. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Door")
	bool RequestClose();

	/** A destructible wall is shot through: it needs no power any more and may open. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Door")
	void BreakThrough();

	/** Server: not broken, sealed by a fight, without power or held shut by the level. */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool CanOpen() const;

	/** Once it may open it is meant to stay open, not to wait for somebody near. */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool ShouldStayOpen() const;

	UFUNCTION(BlueprintPure, Category = "Door")
	ETileState GetTileState() const;

	/** Somebody is in the Approach zone. */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsPawnNear() const;

	/** Every machine: it opened or shut. bInstant: the door just appeared, show it so without an animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Door")
	void OnOpenChanged(bool bNowOpen, bool bInstant);

	/** Every machine: ready, sealed, without power or broken now; comes before the OnOpenChanged it causes. */
	UFUNCTION(BlueprintNativeEvent, Category = "Door")
	void OnTileStateChanged(ETileState NewState, bool bInstant);

	/** Every machine: a reward room wall that can be shot through from now on. */
	UFUNCTION(BlueprintNativeEvent, Category = "Door")
	void OnBecameDestructible();

	/** Durability of a destructible reward room wall (LevelGenerationRules A8). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = 1))
	float DestructibleDurability = 0.f;

	/** Effort of shooting it through (TileStates R15), like ULevelStateComponent::Effort. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = 0))
	int32 DestructibleEffort = 0;

	/** Server: a reward room wall that opens when shot through (its puzzle found no slots, LevelGenerationRules A8). */
	void MakeDestructible();
	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsDestructible() const { return bDestructible; }

	/** Server, before FinishSpawning: the role in the plan, turned into the initial state and settings (TileStates R7). */
	void SetState(ELevelDoorState InState);
	UFUNCTION(BlueprintPure, Category = "Door", meta = (DisplayName = "Get Door Role"))
	ELevelDoorState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bOpen; }

	/** Somebody stands in the doorway: the door does not close on them (TileStates R6a). */
	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsDoorwayTaken() const;

	/** Server: a fight in its block starts / ends. */
	void SetArenaLocked(bool bLocked);
	/** Sealed by a fight. */
	bool IsArenaLocked() const;

	/** Server: while held it stays open and no fight seals it, else the boss fight would cut the boss or the player off (TileStates R21a). */
	void SetHeldOpen(bool bHeld);
	bool IsHeldOpen() const { return bHeldOpen; }

	/** Server: while held it opens for nobody, ready or not (a boss waits behind it). */
	void SetHeldShut(bool bHeld);

	/** In the Approach zone. */
	bool IsNear(const AActor& Actor) const;

	/** Server: needs no power any more (a wall shot through). A door with sources linked keeps listening to them. */
	void Unseal();

	/** Server: the level's look; its frame wears it on every machine (TileActor R17). */
	void SetLook(const ULevelTheme* InTheme, const ULevelRoomStyle* InStyle);

	/** The wall around the opening: only it wears the theme, shots at it do not break the door. */
	virtual const USceneComponent* GetThemedPart() const override { return Frame; }

	/** Its state and power links (TileStates R5). */
	ULevelStateComponent* GetStates() const { return States; }

	/** The rows of its blueprint showing its state (StateIndicators R6). */
	TArray<UStateIndicatorComponent*> GetIndicators() const;

	/** Its blueprint's lamps of the power sources (TileStates R38d). */
	TArray<ULevelPowerLampsComponent*> GetPowerLamps() const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	/** Held open it cannot be sealed, on every machine. */
	void ApplyHeldOpen();
	void SetOpen(bool bNowOpen);
	/** Server: the level's rules without the graph: held open it opens, one that may not be open shuts. */
	void ApplyRules();
	/** Shows its state and tells the blueprint what changed since the last time. */
	void Refresh();
	void NotifyBlueprint(bool bInstant);
	void UpdateLamps();

	UFUNCTION()
	void OnRep_Door();
	UFUNCTION()
	void OnRep_Look();

	/** The parts of the wall around the opening stand under it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> Frame;

	/** The opening itself: the door does not close while a pawn reaches into it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> Doorway;

	/** Who is in it is near the door; overlaps pawns. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> Approach;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<ULevelStateComponent> States;

	UPROPERTY(ReplicatedUsing = OnRep_Look)
	TObjectPtr<const ULevelTheme> Theme;

	UPROPERTY(ReplicatedUsing = OnRep_Look)
	TObjectPtr<const ULevelRoomStyle> Style;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	ELevelDoorState State = ELevelDoorState::Unlocked;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	bool bOpen = false;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	bool bDestructible = false;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	bool bHeldOpen = false;

	/** Server only: clients see bOpen. */
	bool bHeldShut = false;

	/** The blueprint knows the door: it hears of changes from now on. */
	bool bAppeared = false;
	/** What it was told last. */
	bool bToldOpen = false;
	bool bToldDestructible = false;
	ETileState ToldState = ETileState::Ready;
};
