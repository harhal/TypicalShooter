// Damage receiver for actors with an ability system: applies the shot damage effect to the owner's ASC, after the
// owner's defences (IncomingDamage: armor, receiver abilities R9).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Shooting/ShotDamageReceiver.h"
#include "GasDamageReceiverComponent.generated.h"

class UGameplayEffect;

DECLARE_MULTICAST_DELEGATE_TwoParams(FShotDamageReceived, const FShotDamage&, const FHitResult&);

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

	/** Server: a hit arrived, fired before its damage is applied (so before a depletion it causes). */
	FShotDamageReceived& GetDamageReceivedDelegate() { return DamageReceived; }

	/** Server: Source scales every incoming hit by Scale (before the defences) until cleared; the scales of all sources
	 *  multiply (e.g. the buffer's link, enemy tactics R17). */
	void SetIncomingScale(const UObject* Source, float Scale);
	void ClearIncomingScale(const UObject* Source);
	float GetIncomingScale() const;

private:
	FShotDamageReceived DamageReceived;
	TMap<TObjectKey<UObject>, float> IncomingScales;
};
