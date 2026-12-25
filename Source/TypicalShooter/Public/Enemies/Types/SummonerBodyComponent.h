// What the summoner's body tells its animation blueprint on every machine (Docs/Features/SummonerBody.md R8, R10, R11): the
// state it is in and the hits it takes. Which clip a state plays and how a hit rocks the pose is the blueprint's business.

#pragma once

#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "SummonerBodyComponent.generated.h"

struct FHitResult;
struct FShotDamage;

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
/** Direction: where the shot flew, in the summoner's own space (X is its front). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSummonerBodyHit, FVector, Direction, float, Damage);

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API USummonerBodyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USummonerBodyComponent();

	/** Every machine. */
	UPROPERTY(BlueprintAssignable, Category = "Body")
	FSummonerBodyStateChanged OnStateChanged;

	/** Every machine; damage without a direction (a floor zone) tells nothing. */
	UPROPERTY(BlueprintAssignable, Category = "Body")
	FSummonerBodyHit OnHit;

	/** Server. */
	void SetState(ESummonerBodyState NewState);

	UFUNCTION(BlueprintPure, Category = "Body")
	ESummonerBodyState GetState() const { return State; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	void HandleDamage(const FShotDamage& Damage, const FHitResult& Hit);

	/** Direction in the world. A lost one only costs a swing. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastHit(FVector_NetQuantizeNormal Direction, float Damage);

	UFUNCTION()
	void OnRep_State();

	UPROPERTY(ReplicatedUsing = OnRep_State)
	ESummonerBodyState State = ESummonerBodyState::Calm;
};
