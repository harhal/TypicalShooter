// An enemy in the materialization circle (Materialization R9-R12, R17): until the circle is at its top it stands still, takes no damage
// and lets every machine show the shots that did nothing; the dead do not vanish. So does one that came on somebody else's body, in their circle.

#pragma once

#include "ActiveGameplayEffectHandle.h"
#include "Materialization/MaterializationComponent.h"
#include "EnemyMaterializationComponent.generated.h"

struct FShotDamage;
struct FHitResult;

UCLASS(ClassGroup = (Enemies))
class TYPICALSHOOTER_API UEnemyMaterializationComponent : public UMaterializationComponent
{
	GENERATED_BODY()

public:
	/** Every machine: its own pass goes, or the appearance of who it came on. */
	bool IsHeld() const { return GetPass() != EMaterializationPass::None || (Carrier.IsValid() && Carrier->GetPass() == EMaterializationPass::Appear); }

	/** Every machine: it sits on the owner of NewCarrier, whose circle is its own too; null: no more. */
	void RideIn(UMaterializationComponent* NewCarrier);

protected:
	virtual void BeginPlay() override;
	virtual bool CanVanish() const override;
	virtual void HandleStarted(EMaterializationPass Pass) override;
	virtual void HandleDone(EMaterializationPass Pass) override;

private:
	/** Server: it does nothing and takes nothing. */
	void Hold();
	void Release();

	UFUNCTION()
	void HandleCarrierDone(EMaterializationPass Pass);

	void HandleHitBlocked(const FShotDamage& Damage, const FHitResult& Hit);

	TWeakObjectPtr<UMaterializationComponent> Carrier;
	FActiveGameplayEffectHandle Invulnerable;
};
