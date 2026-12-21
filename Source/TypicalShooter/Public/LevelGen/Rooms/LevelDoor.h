// A door between two blocks of a layered level (LevelRooms R7): a panel filling a doorway, or bars for a broken door.
// Shut in every tile state but Ready (TileStates R6): a ready door opens while a pawn is near or stays open. Its role in the
// plan (ELevelDoorState) only sets its initial state and settings. The server decides whether it is open (replicated).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelDoor.generated.h"

class ULevelPowerLampsComponent;
class ULevelStateComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class UStateIndicatorComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelDoor : public AActor
{
	GENERATED_BODY()

public:
	ALevelDoor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Doorway size (width, height); the origin is the middle of the doorway on the floor, +X across the face. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	FVector2D Size = FVector2D(200.f, 300.f);

	/** Auto doors open while a pawn is this close (horizontally) to the doorway. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = 0, Units = "cm"))
	float OpenRadius = 350.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	TSoftObjectPtr<UMaterialInterface> ClosedMaterial;

	/** A door that cannot be used now. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	TSoftObjectPtr<UMaterialInterface> LockedMaterial;

	/** A reward room wall: looks like a wall, a bit off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	TSoftObjectPtr<UMaterialInterface> RewardRoomWallMaterial;

	/** Durability of a destructible reward room wall (LevelGenerationRules A8). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = 1))
	float DestructibleDurability = 300.f;

	/** Effort of shooting it through (TileStates R15), like ULevelStateComponent::Effort. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = 0))
	int32 DestructibleEffort = 1;

	/** Server: a reward room wall that opens when shot through (its puzzle found no slots, LevelGenerationRules A8). */
	void MakeDestructible();
	bool IsDestructible() const { return bDestructible; }

	/** Server, before FinishSpawning: the role in the plan, turned into the initial state and settings (TileStates R7). */
	void SetState(ELevelDoorState InState);
	ELevelDoorState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bOpen; }

	/** Somebody stands in the doorway: the door does not close on them (TileStates R6a). */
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

	/** Who stands here has an automatic door open. */
	bool IsNear(const AActor& Actor) const;

	/** Server: needs no power any more (a wall shot through). A door with sources linked keeps listening to them. */
	void Unseal();

	/** Its state and power links (TileStates R5). */
	ULevelStateComponent* GetStates() const { return States; }

	UStaticMeshComponent* GetPanel() const { return Panel; }
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetBars() const { return Bars; }

	/** The lamp rows above the doorway, front and back (StateIndicators R6). */
	TArray<UStateIndicatorComponent*> GetIndicators() const { return { FrontLamps, BackLamps }; }

	/** Its power lamps above those, front and back: each shows the sources on its side (TileStates R38d). */
	TArray<ULevelPowerLampsComponent*> GetPowerLamps() const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	/** Held open it cannot be sealed, on every machine. */
	void ApplyHeldOpen();
	/** Ready, it stays open instead of opening for a pawn. */
	bool StaysOpen() const;
	/** Server: open or close by the state and pawns nearby. */
	void UpdateOpen();
	bool IsPawnNear() const;
	void UpdateVisuals();

	UFUNCTION()
	void OnRep_Door();

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TArray<TObjectPtr<UStaticMeshComponent>> Bars;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<ULevelStateComponent> States;

	/** Lamp rows above the doorway on the +X / -X side (StateIndicators R6). */
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UStateIndicatorComponent> FrontLamps;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UStateIndicatorComponent> BackLamps;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<ULevelPowerLampsComponent> FrontPowerLamps;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<ULevelPowerLampsComponent> BackPowerLamps;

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

	static constexpr int32 BarCount = 5;
	static constexpr float Thickness = 20.f;
	/** Its slots (BiomeSettings R19): a bypass mechanism on either side. */
	static constexpr float MechanismSlotDistance = 160.f;
	/** Lamp rows: off the door plane (clear of a 40 cm wall) and above the doorway, the power lamps above the state ones. */
	static constexpr float LampDepth = 32.f;
	static constexpr float PowerLampDepth = 45.f;
	static constexpr float PowerLampHeight = 75.f;
	static constexpr float LampHeight = 25.f;
	/** Pawns are sensed this often (server). */
	static constexpr float SenseInterval = 0.2f;
};
