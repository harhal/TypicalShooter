// A service robot's two states (ServiceRobots R7-R9, R11, R12): it works, or it attacks a player because the guards know of one or
// because it was shot at. Only while it attacks does it belong to the group that fights, with a role and attack tokens, and
// carries the tag Enemy.State.Hostile, which its tree asks for. The server decides; every machine hears of a change.

#pragma once

#include "Components/ActorComponent.h"
#include "ServiceRobotAlertComponent.generated.h"

class AEnemyCharacter;
struct FHitResult;
struct FShotDamage;

DECLARE_MULTICAST_DELEGATE_OneParam(FServiceRobotAttackingChanged, bool /*bAttacking*/);

UCLASS(ClassGroup = (Recycling), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UServiceRobotAlertComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UServiceRobotAlertComponent();

	/** It attacks who shot it for this long. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Service Robot", meta = (ClampMin = "0", Units = "s"))
	float GrudgeTime = 0.f;

	/** ... and so do the service robots this close to it. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Service Robot", meta = (ClampMin = "0", Units = "cm"))
	float GrudgeRadius = 0.f;

	UFUNCTION(BlueprintPure, Category = "Service Robot")
	bool IsAttacking() const { return bAttacking; }

	/** Server: whom it attacks; null: it works. */
	APawn* GetFoe() const { return Foe.Get(); }

	/** Server: it, and only it, was given a reason to attack Shooter. */
	void Provoke(APawn& Shooter);

	/** Every machine. */
	FServiceRobotAttackingChanged& GetAttackingChangedDelegate() { return AttackingChanged; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;

private:
	void HandleDamage(const FShotDamage& Damage, const FHitResult& Hit);

	/** The player the nearest guard is after. */
	APawn* FindGuardsTarget() const;

	void SetAttacking(bool bNow);

	UFUNCTION()
	void OnRep_Attacking() { AttackingChanged.Broadcast(bAttacking); }

	UPROPERTY(ReplicatedUsing = OnRep_Attacking)
	bool bAttacking = false;

	FServiceRobotAttackingChanged AttackingChanged;
	TWeakObjectPtr<APawn> Foe;
	TWeakObjectPtr<APawn> Shooter;
	double ShotAt = 0.0;
};
