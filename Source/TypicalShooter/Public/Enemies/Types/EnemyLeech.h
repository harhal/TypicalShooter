// The leech DM-LA (BloodAndLeech R5-R10): a small service robot that looks for blood on the floor and drinks it. It leaves
// everybody alone until a player shoots it, then it bites that player once. Not one of the group that fights the player. What it
// does and when is its behaviour tree's; here is whom it is after, its tank, and how it holds on to somebody.

#pragma once

#include "Enemies/EnemyCharacter.h"
#include "EnemyLeech.generated.h"

class ABloodPuddle;
class UBloodTankComponent;
class UEnemyTelegraphComponent;
class ULeechBodyComponent;
struct FShotDamage;

UCLASS()
class TYPICALSHOOTER_API AEnemyLeech : public AEnemyCharacter
{
	GENERATED_BODY()

public:
	AEnemyLeech(const FObjectInitializer& ObjectInitializer);

	/** A shot is forgotten after this long without a bite. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech", meta = (ClampMin = "0", Units = "s"))
	float ProvokedTime = 0.f;

	/** With a full tank it walks at this share of its speed. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech", meta = (ClampMin = "0", ClampMax = "1"))
	float FullSpeedShare = 0.f;

	/** Where it holds on, from the middle of whom it bites. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Enemy|Leech")
	FVector HoldOffset = FVector::ZeroVector;

	UFUNCTION(BlueprintPure, Category = "Enemy|Leech")
	UBloodTankComponent* GetTank() const { return Tank; }

	/** What its animation blueprint follows. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Leech")
	ULeechBodyComponent* GetLeechBody() const { return Body; }

	UEnemyTelegraphComponent* GetTelegraph() const { return Telegraph; }

	/** Who shot it lately and was not bitten for it yet; nobody while the tank is full. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Leech")
	APawn* GetProvoker() const;

	/** Server: the bite is done. */
	void ForgetProvoker() { Provoker = nullptr; }

	/** Who shot it first, else the nearest blood; nothing while the tank is full. */
	virtual AActor* ChooseTarget() const override;
	virtual void SkipTarget(const AActor& Unreachable) override;

	/** Server: hangs on Victim, face to them; false: it does already. */
	bool HoldOn(APawn& Victim);
	/** Server: drops off, next to whom it hung on. */
	void LetGo();

	/** On every machine. */
	UFUNCTION(BlueprintPure, Category = "Enemy|Leech")
	bool IsHoldingOn() const { return bHoldsOn; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

protected:
	virtual void BeginPlay() override;

private:
	ABloodPuddle* FindNearestPuddle() const;
	void HandleDamage(const FShotDamage& Damage, const FHitResult& Hit);
	void HandleTankChanged();
	void SpillTank(AEnemyCharacter* Dead);

	UFUNCTION()
	void OnRep_HoldsOn();

	UPROPERTY(ReplicatedUsing = OnRep_HoldsOn)
	bool bHoldsOn = false;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Leech")
	TObjectPtr<UBloodTankComponent> Tank;

	UPROPERTY(VisibleAnywhere, Category = "Enemy|Leech")
	TObjectPtr<UEnemyTelegraphComponent> Telegraph;

	UPROPERTY(Transient)
	TObjectPtr<ULeechBodyComponent> Body;

	TWeakObjectPtr<APawn> Provoker;
	double ProvokedUntil = 0.0;
	/** Walking speed with room in the tank. */
	float Speed = 0.f;
	TArray<TWeakObjectPtr<const AActor>> Skipped;
};
