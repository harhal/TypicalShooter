// Staggers its enemy (enemy tactics R3): listens to the owner's health on the server, feeds FEnemyStaggerMeter and, when a
// stagger starts, interrupts the owner's attack and applies UEnemyStaggerEffect: staggered = has its tag. The AI controller reads IsStaggered to stand still and drop its token.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Enemies/Tactics/EnemyStagger.h"
#include "EnemyStaggerComponent.generated.h"

struct FOnAttributeChangeData;

DECLARE_MULTICAST_DELEGATE(FEnemyStaggeredNative);

UCLASS(ClassGroup = (Enemy), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UEnemyStaggerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Per enemy class (set on the component in the enemy blueprint). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stagger")
	FEnemyStaggerSettings Settings;

	UFUNCTION(BlueprintPure, Category = "Stagger")
	bool IsStaggered() const;

	/** Server: staggers for Duration whatever the damage taken: what the owner does breaks off. */
	void Stagger(float Duration);

	/** A stagger started (server). */
	FEnemyStaggeredNative& GetStaggeredDelegate() { return StaggeredDelegate; }

	/** World time of the last damage taken (enemy tactics R4: under fire). */
	double GetLastDamageTime() const { return LastDamageTime; }

protected:
	virtual void BeginPlay() override;

private:
	void OnHealthChanged(const FOnAttributeChangeData& Data);

	FEnemyStaggerMeter Meter;
	double LastDamageTime = -UE_BIG_NUMBER;
	FEnemyStaggeredNative StaggeredDelegate;
};
