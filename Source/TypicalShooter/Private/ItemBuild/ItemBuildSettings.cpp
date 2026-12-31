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

float FItemPropertyInfo::Round(const float Value) const
{
	FNumberFormattingOptions Options;
	Options.MaximumFractionalDigits = FractionDigits;
	Options.UseGrouping = false;
	return FCString::Atof(*FText::AsNumber(Value, &Options, FInternationalization::Get().GetInvariantCulture()).ToString());
}

const FItemPropertyInfo* UItemBuildSettings::FindProperty(const FGameplayTag& Property) const
{
	return Properties.FindByPredicate([&Property](const FItemPropertyInfo& Info) { return Info.Property == Property; });
}

const FItemRoleInfo* UItemBuildSettings::FindRole(const FGameplayTag& Role) const
{
	return Roles.FindByPredicate([&Role](const FItemRoleInfo& Info) { return Info.Role == Role; });
}

float UItemBuildSettings::ClampValue(const FGameplayTag& Property, const float Value) const
{
	const FItemPropertyInfo* Info = FindProperty(Property);
	return Info ? Info->Clamp(Value) : Value;
}
