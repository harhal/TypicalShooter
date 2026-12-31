#include "NeoPlasma/NeoPlasmaBattery.h"

#include "Misc/DataValidation.h"
#include "NeoPlasma/NeoPlasmaCore.h"

bool FNeoPlasmaBattery::Accepts(const AActor& Thing) const
{
	return !bExploded && CoresLeft < Slots && CoreClass && Thing.IsA(CoreClass);
}

FText FNeoPlasmaBattery::GetCoreName() const
{
	return CoreClass ? CoreClass.GetDefaultObject()->DisplayName : FText::GetEmpty();
}

ANeoPlasmaCore* FNeoPlasmaBattery::TakeOut(UWorld& World, const FVector& Place, const float DamageScale)
{
	if (!HasCores())
	{
		return nullptr;
	}
	--CoresLeft;
	return ANeoPlasmaCore::Drop(World, CoreClass, FTransform(Place), FVector::ZeroVector, DamageScale);
}

void FNeoPlasmaBattery::PutIn(AActor& Thing)
{
	++CoresLeft;
	Thing.Destroy();
}

void FNeoPlasmaBattery::Spend()
{
	CoresLeft = 0;
	bExploded = true;
}

#if WITH_EDITOR
void FNeoPlasmaBattery::Validate(FDataValidationContext& Context) const
{
	if (!Blast.IsComplete())
	{
		Context.AddError(INVTEXT("The battery explodes without a blast or a pool: Blast."));
	}
	if (!CoreClass || Slots <= 0 || Cores > Slots)
	{
		Context.AddError(INVTEXT("The battery has no places or more cores than places: Core Class, Slots, Cores."));
	}
}
#endif
