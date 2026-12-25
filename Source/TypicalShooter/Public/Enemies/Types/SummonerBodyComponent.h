// What the summoner's body tells its animation blueprint on every machine (Docs/Features/SummonerBody.md R8, R10, R11): the
// state it is in and the hits it takes. Which clip a state plays and how a hit rocks the pose is the blueprint's business.

#pragma once

#include "Enemies/Types/EnemyBodyHitsComponent.h"
#include "SummonerBodyComponent.generated.h"

UENUM(BlueprintType)
enum class ESummonerBodyState : uint8
{
	Calm,
	/** Holds the ritual. */
	Ritual,
	/** The ritual is done, the minions came; stays until the next ritual or a stagger. */
	Summon,
	/** The ritual was broken; stays until the next ritual or a stagger. */
	RitualBreak,
	Stagger,
	Death,
};

/** bInstant: the body just appeared here in this state, show it so without playing how it got there. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSummonerBodyStateChanged, ESummonerBodyState, NewState, bool, bInstant);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API USummonerBodyComponent : public UEnemyBodyHitsComponent
{
	GENERATED_BODY()

public:
	/** Every machine. */
	UPROPERTY(BlueprintAssignable, Category = "Body")
	FSummonerBodyStateChanged OnStateChanged;

	/** Server. */
	void SetState(ESummonerBodyState NewState);

	UFUNCTION(BlueprintPure, Category = "Body")
	ESummonerBodyState GetState() const { return State; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnRep_State();

	UPROPERTY(ReplicatedUsing = OnRep_State)
	ESummonerBodyState State = ESummonerBodyState::Calm;
};
