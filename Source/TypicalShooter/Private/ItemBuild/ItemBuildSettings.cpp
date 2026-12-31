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

const FItemTagLook* UItemBuildSettings::FindLook(const FGameplayTag& RoleOrKind) const
{
	if (const FItemRoleInfo* Role = FindRole(RoleOrKind))
	{
		return Role;
	}
	return Kinds.FindByPredicate([&RoleOrKind](const FItemKindInfo& Info) { return Info.Kind == RoleOrKind; });
}

const FItemTraitInfo* UItemBuildSettings::FindTrait(const FGameplayTag& Trait) const
{
	return Traits.FindByPredicate([&Trait](const FItemTraitInfo& Info) { return Info.Trait == Trait; });
}

float UItemBuildSettings::ClampValue(const FGameplayTag& Property, const float Value) const
{
	const FItemPropertyInfo* Info = FindProperty(Property);
	return Info ? Info->Clamp(Value) : Value;
}
