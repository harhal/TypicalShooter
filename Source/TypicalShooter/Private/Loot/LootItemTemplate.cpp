#include "Loot/LootItemTemplate.h"

#if WITH_EDITOR

#include "Misc/DataValidation.h"

namespace LootItemTemplatePrivate
{
	void CheckReceiver(const FLootReceiverParams& Receiver, FDataValidationContext& Context)
	{
		if (!Receiver.Ability)
		{
			Context.AddError(INVTEXT("The receiver does nothing: Receiver -> Ability."));
		}
		if (Receiver.Type == EReceiverSlot::Weapon && Receiver.ReloadTime.Min <= 0.f)
		{
			Context.AddError(INVTEXT("The weapon needs a reload time: Receiver -> Reload Time."));
		}
		if (Receiver.Type == EReceiverSlot::Grenade
			&& FMath::Min3(Receiver.Grenade.ThrowSpeed, Receiver.Grenade.FuseTime, Receiver.Grenade.Radius) <= 0.f)
		{
			Context.AddError(INVTEXT("The grenade needs a speed, a fuse and a radius: Receiver -> Grenade."));
		}
		if (Receiver.Type == EReceiverSlot::Shield && FMath::Min(Receiver.Shield.Capacity, Receiver.Shield.Duration) <= 0.f)
		{
			Context.AddError(INVTEXT("The shield needs a capacity and a duration: Receiver -> Shield."));
		}
	}

	void CheckSource(const FLootSourceParams& Source, FDataValidationContext& Context)
	{
		if (Source.Refill != EPowerSourceRefill::None && Source.RefillTime.Min <= 0.f)
		{
			Context.AddError(INVTEXT("The source needs a refill time: Source -> Refill Time."));
		}
		if (Source.Refill == EPowerSourceRefill::Pain && Source.HealthCostPercent.Min <= 0.f)
		{
			Context.AddError(INVTEXT("The pain converter takes no health: Source -> Health Cost Percent."));
		}
	}
}

EDataValidationResult ULootItemTemplate::IsDataValid(FDataValidationContext& Context) const
{
	if (ItemType == EPowerItemType::Receiver)
	{
		LootItemTemplatePrivate::CheckReceiver(Receiver, Context);
	}
	if (ItemType == EPowerItemType::Source)
	{
		LootItemTemplatePrivate::CheckSource(Source, Context);
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}

#endif
