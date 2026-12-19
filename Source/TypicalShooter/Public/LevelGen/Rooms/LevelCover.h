// Cover on an arena (LevelStructures R3, R5): a slab (full / half, maybe destructible), a hexagonal pillar or a corner of
// two walls (TileOccupancy R7). The server spawns it
// (replicated); destructible cover breaks for everyone at zero durability and stops blocking.

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTilePrefabActor.h"
#include "LevelGen/Rooms/LevelCoverMagnet.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "LevelCover.generated.h"

class UMaterialInterface;
class USimpleDamageReceiverComponent;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelCover : public ALevelTilePrefabActor
{
	GENERATED_BODY()

public:
	ALevelCover();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Slab length (along local Y, corner to corner of its cell); a corner's two walls are half of it each, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float Length = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float Thickness = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float FullHeight = 220.f;

	/** As high as full cover while there is no crouching (TileOccupancy R6); lower it (~110) once there is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float HalfHeight = 220.f;

	/** Across the flats of the hexagonal pillar (flats facing local X); still hides a character (R3, TileOccupancy R6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float PillarSize = 160.f / 1.5f;

	/** Floor to ceiling; the builder sets the room height (one layer, two in a tall room). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float PillarHeight = 600.f;

	/** Durability of destructible cover (any damage type). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 1))
	float DestructibleDurability = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover")
	TSoftObjectPtr<UMaterialInterface> Material;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover")
	TSoftObjectPtr<UMaterialInterface> DestructibleMaterial;

	/** Server, before FinishSpawning. */
	void SetKind(ELevelCoverKind InKind);
	ELevelCoverKind GetKind() const { return Kind; }
	bool IsDestructible() const;

	/** Top of the cover above its floor. */
	float GetHeight() const;

	/** Lower than full cover: a character behind it is seen standing (enemies peek over it). */
	bool IsLow() const { return GetHeight() < FullHeight; }

	/** Seen from above: the slab's or the pillar's rectangle around the actor, a corner's two walls. */
	TArray<FLevelCoverFootprint> GetFootprints() const;

	/**
	 * Server, a pillar only (TileOccupancy R3b): slides from where it stands towards the nearest of Beside (cover in the
	 * neighbouring cells) until it touches it, at most MaxShift (within its cell). Slabs and corners stay put.
	 */
	void MagnetTo(const TArray<const ALevelCover*>& Beside, float MaxShift);

	/** A destructible cover used up its durability. */
	UFUNCTION(BlueprintPure, Category = "Cover")
	bool IsBroken() const { return bBroken; }

	UStaticMeshComponent* GetBody() const { return Body; }
	USimpleDamageReceiverComponent* GetDamageReceiver() const { return DamageReceiver; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	void OnDepleted();
	void UpdateShape();
	void UpdateBroken();

	UFUNCTION()
	void OnRep_Cover();

	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<UStaticMeshComponent> Body;

	/** With Body (turned 0°) the pillar's hexagon: the same bar turned 60° and 120°; on a corner Body and PillarSide60 are
	 *  its two walls; hidden on slabs. */
	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<UStaticMeshComponent> PillarSide60;

	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<UStaticMeshComponent> PillarSide120;

	/** Body and the pillar sides. */
	TArray<UStaticMeshComponent*> GetParts() const;

	/** Size, place and yaw of each part shown for the kind (relative to the actor). */
	struct FPartShape
	{
		FVector Size;
		FVector2D Offset;
		float Yaw = 0.f;
	};
	TArray<FPartShape> GetPartShapes() const;

	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<USimpleDamageReceiverComponent> DamageReceiver;

	UPROPERTY(ReplicatedUsing = OnRep_Cover)
	ELevelCoverKind Kind = ELevelCoverKind::Full;

	UPROPERTY(ReplicatedUsing = OnRep_Cover)
	bool bBroken = false;
};
