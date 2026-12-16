// A door between two blocks of a layered level (LevelRooms R7): a panel filling a doorway, or bars for a broken door.
// Server decides whether it is open (replicated); auto doors open while a pawn is near.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelDoor.generated.h"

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

	/** An arena door during the fight, a sealed mechanism / elevator door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	TSoftObjectPtr<UMaterialInterface> LockedMaterial;

	/** A secret wall: looks like a wall, a bit off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door")
	TSoftObjectPtr<UMaterialInterface> SecretMaterial;

	/** Durability of a destructible secret wall (LevelGenerationRules A8). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Door", meta = (ClampMin = 1))
	float DestructibleDurability = 300.f;

	/** Server: a secret wall that opens when shot through (its puzzle found no slots, LevelGenerationRules A8). */
	void MakeDestructible();
	bool IsDestructible() const { return bDestructible; }

	/** Server, before FinishSpawning. */
	void SetState(ELevelDoorState InState);
	ELevelDoorState GetState() const { return State; }

	UFUNCTION(BlueprintPure, Category = "Door")
	bool IsOpen() const { return bOpen; }

	/** Server: an arena door locks for the fight (closed, pawns or not) and unlocks after it. */
	void SetArenaLocked(bool bLocked);
	bool IsArenaLocked() const { return bArenaLocked; }

	/** Server: a mechanism door then opens by itself, a secret wall / elevator door stays open. Others ignore it. */
	void Unseal();
	bool IsUnsealed() const { return bUnsealed; }

	/** Whether the door would let a pawn through now (open, or auto and not locked). */
	bool IsAuto() const;

	UStaticMeshComponent* GetPanel() const { return Panel; }
	const TArray<TObjectPtr<UStaticMeshComponent>>& GetBars() const { return Bars; }

	/** The lamp rows above the doorway, front and back (StateIndicators R6). */
	TArray<UStateIndicatorComponent*> GetIndicators() const { return { FrontLamps, BackLamps }; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	/** Server: open or close by the state, locks and pawns nearby. */
	void UpdateOpen();
	bool IsPawnNear() const;
	void UpdateVisuals();

	UFUNCTION()
	void OnRep_Door();

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UStaticMeshComponent> Panel;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TArray<TObjectPtr<UStaticMeshComponent>> Bars;

	/** Lamp rows above the doorway on the +X / -X side (StateIndicators R6). */
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UStateIndicatorComponent> FrontLamps;

	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UStateIndicatorComponent> BackLamps;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	ELevelDoorState State = ELevelDoorState::Unlocked;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	bool bOpen = false;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	bool bArenaLocked = false;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	bool bUnsealed = false;

	UPROPERTY(ReplicatedUsing = OnRep_Door)
	bool bDestructible = false;

	static constexpr int32 BarCount = 5;
	static constexpr float Thickness = 20.f;
	/** Lamp rows: off the door plane (clear of a 40 cm wall) and above the doorway. */
	/** Its slots (BiomeSettings R19): a puzzle's lamps over the doorway, a bypass mechanism on either side. */
	static constexpr float LampSlotGap = 40.f;
	static constexpr float MechanismSlotDistance = 160.f;
	static constexpr float LampDepth = 32.f;
	static constexpr float LampHeight = 25.f;
	/** Pawns are sensed this often (server). */
	static constexpr float SenseInterval = 0.2f;
};
