// Damage receiver for actors with an ability system: applies the shot damage effect to the owner's ASC, after the
// owner's defences (IncomingDamage: armor).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Shooting/ShotDamageReceiver.h"
#include "GasDamageReceiverComponent.generated.h"

class UGameplayEffect;

DECLARE_MULTICAST_DELEGATE_TwoParams(FShotDamageReceived, const FShotDamage&, const FHitResult&);
DECLARE_DELEGATE_RetVal(bool, FShotProtection);
DECLARE_DELEGATE_RetVal_OneParam(float, FShotDamageScale, const FHitResult&);

UCLASS(ClassGroup = (Shooting), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UGasDamageReceiverComponent : public UActorComponent, public IShotDamageReceiver
{
	GENERATED_BODY()

public:
	UGasDamageReceiverComponent();

	/** Effect applied per hit; gets each damage type as a SetByCaller magnitude under its Damage.Type.* tag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffect;

	virtual void ReceiveShotDamage(const FShotDamage& Damage, const FHitResult& Hit) override;
	virtual bool IsProtected() const override { return Protection.IsBound() && Protection.Execute(); }

	/** Every machine: whether shots do nothing to the owner now; unbound: they do. */
	FShotProtection& GetProtection() { return Protection; }

	/** Server: a hit arrived while the owner was protected, instead of the delegate below. */
	FShotDamageReceived& GetHitBlockedDelegate() { return HitBlocked; }

	/** Server: a hit arrived, fired before its damage is applied (so before a depletion it causes). */
	FShotDamageReceived& GetDamageReceivedDelegate() { return DamageReceived; }

	/** Server: how much of a hit's damage the owner takes, by where it hit; unbound: all of it. */
	FShotDamageScale& GetDamageScale() { return DamageScale; }

private:
	FShotProtection Protection;
	FShotDamageReceived HitBlocked;
	FShotDamageReceived DamageReceived;
	FShotDamageScale DamageScale;
};
