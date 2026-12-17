// The state of a level object and its power links (TileStates R1-R4, R8-R11): its owner asks GetState / CanUse and reacts
// to the delegates. An object awaits power until every source linked to it powers; whether a source powers is the source's
// own flag, set by its owner and independent of its state (a sealed mechanism keeps powering). Server-authoritative.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LevelGen/States/TileState.h"
#include "LevelStateComponent.generated.h"

class ULevelStateComponent;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLevelStateChanged, ULevelStateComponent*);

UCLASS(ClassGroup = (LevelGen), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API ULevelStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULevelStateComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** States the object takes besides Ready (bits of ETileState, R11). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "State", meta = (Bitmask, BitmaskEnum = "/Script/TypicalShooter.ETileState"))
	int32 SupportedStates = 0;

	/**
	 * How hard it is for the player to have the object powered or to make it power others (R11): a constant of the prefab,
	 * the larger the harder. Rewards behind it get rarer by it. 0 = no work of its own (its sources' work counts).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "State", meta = (ClampMin = 0))
	int32 Effort = 0;

	UFUNCTION(BlueprintPure, Category = "State")
	ETileState GetState() const { return TileStates::Resolve(Conditions, SupportedStates); }

	UFUNCTION(BlueprintPure, Category = "State")
	bool CanUse() const { return TileStates::CanUse(GetState()); }

	/** "Name · no power / sealed / broken" while it cannot be used, Name when ready: for the interaction list. */
	FText AddStateTo(const FText& Name) const;

	/** Server. */
	void SetBroken(bool bBroken);
	/** Server: a fight in the object's room. */
	void SetFight(bool bFight);

	/** Server: awaits power while it has no source either (a wall to shoot through, a door whose source comes later). */
	void SetNeedsPower(bool bInNeedsPower);
	/** Every source powers it, or it needs no power; whatever its state. */
	bool IsPowered() const { return Conditions.bPowered; }

	/** This object gives power to those linked to it (R1a). */
	UFUNCTION(BlueprintPure, Category = "State")
	bool IsPowering() const { return bPowering; }
	/** Server. */
	void SetPowering(bool bInPowering);

	/** Server: the object needs Source's power from now on; false for itself, a ring of sources (R9c) or a repeated link. */
	bool AddSource(ULevelStateComponent* Source);
	const TArray<TObjectPtr<ULevelStateComponent>>& GetSources() const { return Sources; }

	/** Objects this one gives power to, on every machine; some may be null on a client they are not relevant to. */
	const TArray<TObjectPtr<ULevelStateComponent>>& GetTargets() const { return Targets; }

	/** Where the lasers of its links start and end, in the owner's frame (TileStates R36). Replicated: an owner may set it when placed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Replicated, Category = "State")
	FVector LinkOffset = FVector(0.f, 0.f, 100.f);
	FVector GetLinkPoint() const;

	/** Whenever GetState changes, on every machine. */
	FOnLevelStateChanged& GetStateChangedDelegate() { return StateChanged; }
	/** Whenever IsPowering changes, on every machine. */
	FOnLevelStateChanged& GetPoweringChangedDelegate() { return PoweringChanged; }
	/** Whenever sources are linked (or become known to a client). */
	FOnLevelStateChanged& GetSourcesChangedDelegate() { return SourcesChanged; }

private:
	/** Source is this object or takes power from it, directly or not. */
	bool DependsOnThis(const ULevelStateComponent& Source) const;
	void SetConditions(const FTileConditions& InConditions);
	void RefreshPower();

	UFUNCTION()
	void OnRep_Conditions(const FTileConditions& Old);
	UFUNCTION()
	void OnRep_Powering();
	UFUNCTION()
	void OnRep_Sources();

	UPROPERTY(ReplicatedUsing = OnRep_Conditions)
	FTileConditions Conditions;

	UPROPERTY(ReplicatedUsing = OnRep_Powering)
	bool bPowering = false;

	/** Objects this one takes power from; a destroyed one gives none. */
	UPROPERTY(ReplicatedUsing = OnRep_Sources)
	TArray<TObjectPtr<ULevelStateComponent>> Sources;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<ULevelStateComponent>> Targets;

	/** Server: only matters without sources. */
	bool bNeedsPower = false;

	FOnLevelStateChanged StateChanged;
	FOnLevelStateChanged PoweringChanged;
	FOnLevelStateChanged SourcesChanged;
};
