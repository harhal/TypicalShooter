// Staggers its enemy (enemy tactics R3): listens to the owner's health on the server, feeds FEnemyStaggerMeter and, when a
// stagger starts, interrupts the owner's attack. The AI controller reads IsStaggered to stand still and drop its token.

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

	/** A stagger started (server). */
	FEnemyStaggeredNative& GetStaggeredDelegate() { return StaggeredDelegate; }

protected:
	virtual void BeginPlay() override;

private:
	void OnHealthChanged(const FOnAttributeChangeData& Data);
	void StartStagger();

	FEnemyStaggerMeter Meter;
	FEnemyStaggeredNative StaggeredDelegate;
};
