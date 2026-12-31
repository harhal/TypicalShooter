// Cover on an arena (LevelStructures R3, R5): a slab (full / half, maybe destructible), a hexagonal pillar or a corner of
// two walls (TileOccupancy R7). The server spawns it (replicated); destructible cover breaks for everyone at zero
// durability and stops blocking. Where its walls stand and how large they are is counted here: pillars and enemies go by
// it. What the walls look like is its blueprint's (BP_GreyRoom_Cover, NoConstantsInCode R7e).

#pragma once

#include "CoreMinimal.h"
#include "LevelGen/Tiles/LevelTileActor.h"
#include "LevelGen/Rooms/LevelCoverMagnet.h"
#include "LevelGen/Rooms/LevelRoomLayout.h"
#include "Shooting/Smashable.h"
#include "LevelCover.generated.h"

class USimpleDamageReceiverComponent;
class UStaticMeshComponent;

UCLASS()
class TYPICALSHOOTER_API ALevelCover : public ALevelTileActor, public ISmashable
{
	GENERATED_BODY()

public:
	ALevelCover();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Slab length (along local Y, corner to corner of its cell); a corner's two walls are half of it each, cm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_Shape, Category = "Cover", meta = (ClampMin = 0, Units = "cm"))
	float Length = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 0, Units = "cm"))
	float Thickness = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 0, Units = "cm"))
	float FullHeight = 0.f;

	/** As high as full cover while there is no crouching (TileOccupancy R6); lower it (~110) once there is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 0, Units = "cm"))
	float HalfHeight = 0.f;

	/** Across the flats of the hexagonal pillar (flats facing local X); still hides a character (R3, TileOccupancy R6). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cover", meta = (ClampMin = 0, Units = "cm"))
	float PillarSize = 0.f;

	/** Floor to ceiling; the builder sets the room height (one layer, two in a tall room). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, ReplicatedUsing = OnRep_Shape, Category = "Cover", meta = (ClampMin = 0, Units = "cm"))
	float PillarHeight = 0.f;

	/** Server, before FinishSpawning. */
	void SetKind(ELevelCoverKind InKind);

	UFUNCTION(BlueprintPure, Category = "Cover")
	ELevelCoverKind GetKind() const { return Kind; }

	UFUNCTION(BlueprintPure, Category = "Cover")
	bool IsDestructible() const;

	/** Top of the cover above its floor. */
	UFUNCTION(BlueprintPure, Category = "Cover")
	float GetHeight() const;

	/**
	 * Stretches Mesh, whatever its own size, over wall Index of this kind: a slab has one, a corner two, a pillar three
	 * crossing in its middle. A wall the kind lacks and a broken cover's walls are neither seen nor hit. Returns whether
	 * Mesh is shown.
	 */
	UFUNCTION(BlueprintCallable, Category = "Cover")
	bool FitWall(UStaticMeshComponent* Mesh, int32 Index);

	/** Server: a destructible cover breaks now, whatever durability is left. Returns whether it broke. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Cover")
	bool Break();

	/** Server: any cover but a pillar breaks under a heavy blow, one that shots cannot break too (BossCentaur R12). */
	virtual bool Smash() override;
	virtual bool CanBeSmashed() const override;

	/** Every machine: its kind and sizes are known; walls are to be fitted anew. */
	UFUNCTION(BlueprintNativeEvent, Category = "Cover")
	void OnShapeChanged();

	/** Every machine: it broke. bInstant: it was broken before it appeared here, show it so without an animation. */
	UFUNCTION(BlueprintNativeEvent, Category = "Cover")
	void OnBroken(bool bInstant);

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

	USimpleDamageReceiverComponent* GetDamageReceiver() const { return DamageReceiver; }

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	void OnDepleted();
	bool BreakNow();

	UFUNCTION()
	void OnRep_Shape();

	UFUNCTION()
	void OnRep_Broken();

	/** Size, middle and yaw of a wall, relative to the actor. */
	struct FWall
	{
		FVector Size;
		FVector2D Offset;
		float Yaw = 0.f;
	};
	TArray<FWall> GetWalls() const;

	/** Its durability counts for destructible cover only. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cover", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USimpleDamageReceiverComponent> DamageReceiver;

	/** The builder sets it; in the blueprint: what the editor shows. */
	UPROPERTY(EditDefaultsOnly, ReplicatedUsing = OnRep_Shape, Category = "Cover")
	ELevelCoverKind Kind = ELevelCoverKind::Full;

	UPROPERTY(ReplicatedUsing = OnRep_Broken)
	bool bBroken = false;
};
