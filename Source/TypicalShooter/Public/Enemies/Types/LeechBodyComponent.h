// What the body of the leech tells its animation blueprint on every machine (LeechBody R8): what it does now - drinks, crouches,
// flies, hangs on a player, is staggered or stunned, dead - and the hits it takes. Which clip that is, the lights and how the
// blood stands in the tank are the blueprint's business.

#pragma once

#include "Enemies/Types/EnemyBodyHitsComponent.h"
#include "LeechBodyComponent.generated.h"

class AEnemyLeech;

UENUM(BlueprintType)
enum class ELeechBodyState : uint8
{
	/** Stands or creeps. */
	Calm,
	Drink,
	/** Before the jump. */
	Crouch,
	Jump,
	/** Hangs on a player. */
	Hold,
	Stagger,
	Stun,
	Death,
};

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API ULeechBodyComponent : public UEnemyBodyHitsComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Body")
	ELeechBodyState GetState() const { return State; }

	/** Server, every frame. */
	void Follow(const AEnemyLeech& Leech);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	UPROPERTY(Replicated)
	ELeechBodyState State = ELeechBodyState::Calm;
};
