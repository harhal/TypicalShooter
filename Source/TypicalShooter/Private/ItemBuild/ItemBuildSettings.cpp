#include "ItemBuild/ItemBuildSettings.h"

#include "ItemBuild/InventorySlotLayout.h"

float FItemPropertyInfo::Clamp(const float Value) const
{
	const float Raised = FMath::Max(Value, Min);
	return bHasMax ? FMath::Min(Raised, Max) : Raised;
}

FText FItemPropertyInfo::Format(const float Value) const
{
	FNumberFormattingOptions Options;
	Options.MaximumFractionalDigits = FractionDigits;
	return FText::Format(ValueFormat, FText::AsNumber(Value, &Options));
}

const FItemPropertyInfo* UItemBuildSettings::FindProperty(const FGameplayTag& Property) const
{
	return Properties.FindByPredicate([&Property](const FItemPropertyInfo& Info) { return Info.Property == Property; });
}

float UItemBuildSettings::ClampValue(const FGameplayTag& Property, const float Value) const
{
	const FItemPropertyInfo* Info = FindProperty(Property);
	return Info ? Info->Clamp(Value) : Value;
}
