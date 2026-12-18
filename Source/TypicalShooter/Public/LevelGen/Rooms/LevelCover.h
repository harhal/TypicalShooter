// Cover on an arena (LevelStructures R3, R5): a slab (full / half, maybe destructible) or a pillar. The server spawns it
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

	/** Slab length (along local Y), cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float Length = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float Thickness = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float FullHeight = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float HalfHeight = 110.f;

	/** Wide enough to hide a whole character (R3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 10, Units = "cm"))
	float PillarSize = 160.f;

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

	/** Seen from above: the slab's or the pillar's rectangle around the actor. */
	FLevelCoverFootprint GetFootprint() const;

	/**
	 * Server, a pillar only (TileOccupancy R3b): slides from where it stands towards the nearest of Beside (cover in the
	 * neighbouring cells) until it touches it, at most MaxShift (within its cell). Slabs stay put.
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

	UPROPERTY(VisibleAnywhere, Category = "Cover")
	TObjectPtr<USimpleDamageReceiverComponent> DamageReceiver;

	UPROPERTY(ReplicatedUsing = OnRep_Cover)
	ELevelCoverKind Kind = ELevelCoverKind::Full;

	UPROPERTY(ReplicatedUsing = OnRep_Cover)
	bool bBroken = false;
};
