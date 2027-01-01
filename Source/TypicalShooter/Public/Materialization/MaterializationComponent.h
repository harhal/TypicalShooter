// The materialization circle (Materialization): its actor appears, or vanishes from the world, while a circle rises from the floor to
// its top. The server starts a pass; every machine is told when it starts and when the circle is at the top, and a blueprint shows it.

#pragma once

#include "Components/ActorComponent.h"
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

/** Elapsed: seconds since the pass started; not 0 for who joins in the middle of it. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMaterializationStarted, EMaterializationPass, Pass, float, Elapsed);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMaterializationDone, EMaterializationPass, Pass);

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

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

	virtual bool CanVanish() const { return true; }

	/** Every machine, before the events of the same name. */
	virtual void HandleStarted(EMaterializationPass Pass) {}
	virtual void HandleDone(EMaterializationPass Pass) {}

private:
	bool Begin(EMaterializationPass Pass);
	void Follow();
	void Finish();
	void RemoveOwner();

	UFUNCTION()
	void OnRep_Start();

	UPROPERTY(ReplicatedUsing = OnRep_Start)
	FMaterializationStart Start;

	EMaterializationPass Going = EMaterializationPass::None;
	FTimerHandle DoneTimer;
	FTimerHandle RemoveTimer;
};
