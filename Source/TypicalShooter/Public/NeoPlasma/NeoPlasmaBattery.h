// What a container of NeoPlasma has inside (NeoPlasma R4b, R15, R16): places for cores that go off all at once. Shared by the
// container of a level and the tanks of a boss; whoever has one replicates it and shows its changes.

#pragma once

#include "CoreMinimal.h"
#include "NeoPlasma/NeoPlasmaBlast.h"
#include "NeoPlasmaBattery.generated.h"

class ANeoPlasmaCore;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FNeoPlasmaBattery
{
	GENERATED_BODY()

	/** Everything in it goes off at once, however many cores are left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, NotReplicated, Category = "NeoPlasma")
	FNeoPlasmaBlast Blast;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, NotReplicated, Category = "NeoPlasma")
	TSubclassOf<ANeoPlasmaCore> CoreClass;

	/** Places for cores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, NotReplicated, Category = "NeoPlasma", meta = (ClampMin = "0"))
	int32 Slots = 0;

	/** Cores in it at the start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, NotReplicated, Category = "NeoPlasma", meta = (ClampMin = "0"))
	int32 Cores = 0;

	/** Server, before play. A client has none until told: an emptied battery is not sent to who joins later. */
	void Fill() { CoresLeft = FMath::Min(Cores, Slots); }

	int32 GetCoresLeft() const { return CoresLeft; }
	bool HasExploded() const { return bExploded; }
	bool HasCores() const { return CoresLeft > 0; }
	/** A free place for Thing, a core. */
	bool Accepts(const AActor& Thing) const;
	/** Name of what is inside, for the interaction list. */
	FText GetCoreName() const;

	/** Server: a core comes out, loose at Place. Null: it is empty. */
	ANeoPlasmaCore* TakeOut(UWorld& World, const FVector& Place, float DamageScale);
	/** Server: Thing, which it accepts, goes in; the actor is gone. */
	void PutIn(AActor& Thing);
	/** Server: it is spent for good; the holder shows that and lets Blast explode. */
	void Spend();

#if WITH_EDITOR
	void Validate(class FDataValidationContext& Context) const;
#endif

private:
	UPROPERTY()
	int32 CoresLeft = 0;

	UPROPERTY()
	bool bExploded = false;
};
