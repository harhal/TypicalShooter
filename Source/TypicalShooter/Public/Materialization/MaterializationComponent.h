// The materialization circle (Materialization): its actor appears, or vanishes from the world, while a circle rises from the floor to
// its top. The server starts a pass; every machine puts the circle's blueprint (UMaterializationSettings::CircleClass) by the actor, which
// shows the pass, and is told when it starts and when the circle is at the top.

#pragma once

#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "MaterializationComponent.generated.h"

UENUM(BlueprintType)
enum class EMaterializationPass : uint8
{
	None,
	Appear,
	Vanish,
};

USTRUCT()
struct FMaterializationStart
{
	GENERATED_BODY()

	UPROPERTY()
	EMaterializationPass Pass = EMaterializationPass::None;

	/** Server time. */
	UPROPERTY()
	double Time = 0.0;
};

/** Where a pass is now. */
USTRUCT(BlueprintType)
struct FMaterializationProgress
{
	GENERATED_BODY()

	/** Seconds since the pass started. */
	UPROPERTY(BlueprintReadOnly, Category = "Materialization")
	float Elapsed = 0.f;

	/** How much of each part is over, 0-1. */
	UPROPERTY(BlueprintReadOnly, Category = "Materialization")
	float Draw = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Materialization")
	float Rise = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Materialization")
	float Fade = 0.f;
};

/** Elapsed: seconds since the pass started; not 0 for who joins in the middle of it. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMaterializationStarted, EMaterializationPass, Pass, float, Elapsed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMaterializationDone, EMaterializationPass, Pass);
/** Direction: where the shot flew. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMaterializationHitBlocked, FVector, Location, FVector, Direction);

UCLASS(ClassGroup = (Effects), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UMaterializationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMaterializationComponent();

	/** Server: the actor appears; also before its BeginPlay (deferred spawn). False: a pass is going already, or passes take no time. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Materialization")
	bool Appear();

	/** Server: the actor vanishes and is destroyed after the pass. False: a pass is going already, or it may not vanish (it is dead). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Materialization")
	bool Vanish();

	/** The pass whose circle is not at the top yet; a vanished actor stays in its pass until it is destroyed. */
	UFUNCTION(BlueprintPure, Category = "Materialization")
	EMaterializationPass GetPass() const { return Going; }

	/** Every machine. Nobody is told about a pass that was over before this machine saw the actor. */
	UPROPERTY(BlueprintAssignable, Category = "Materialization")
	FMaterializationStarted OnStarted;

	/** Every machine: the circle is at the top, the body is whole or gone. Not for who joins after that. */
	UPROPERTY(BlueprintAssignable, Category = "Materialization")
	FMaterializationDone OnDone;

	/** Every machine: a shot hit the actor in its pass and did nothing. */
	UPROPERTY(BlueprintAssignable, Category = "Materialization")
	FMaterializationHitBlocked OnHitBlocked;

	/** Server: tell every machine about a shot that did nothing. */
	UFUNCTION(NetMulticast, Unreliable, BlueprintCallable, Category = "Materialization")
	void MulticastHitBlocked(FVector_NetQuantize Location, FVector_NetQuantizeNormal Direction);

	/** Every machine: where the last pass is; all over if there was none. */
	UFUNCTION(BlueprintPure, Category = "Materialization")
	FMaterializationProgress GetProgress() const;

	/** How big a circle the actor needs: the middle of its floor, its radius and height, cm. */
	UFUNCTION(BlueprintPure, Category = "Materialization")
	void GetBodySize(FVector& Floor, float& Radius, float& Height) const;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	virtual bool CanVanish() const { return true; }

	/** Every machine, before the events of the same name. */
	virtual void HandleStarted(EMaterializationPass Pass) {}
	virtual void HandleDone(EMaterializationPass Pass) {}

private:
	float GetElapsed() const;
	bool Begin(EMaterializationPass Pass);
	void Follow();
	void ShowCircle();
	void Finish();
	void RemoveOwner();

	UFUNCTION()
	void OnRep_Start();

	UPROPERTY(ReplicatedUsing = OnRep_Start)
	FMaterializationStart Start;

	EMaterializationPass Going = EMaterializationPass::None;
	/** This machine's own. */
	TWeakObjectPtr<AActor> Circle;

	FTimerHandle DoneTimer;
	FTimerHandle RemoveTimer;
};
