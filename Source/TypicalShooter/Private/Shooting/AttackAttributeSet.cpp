#include "Shooting/AttackAttributeSet.h"

#include "Net/UnrealNetwork.h"
#include "Shooting/ShootingSettings.h"
#include "Shooting/ShootingTags.h"

namespace AttackAttributeSetPrivate
{
	constexpr int32 NumSlots = static_cast<int32>(EAttackSlot::Alternate) + 1;
	constexpr int32 NumAttributes = static_cast<int32>(EAttackAttribute::Count);

	using FTable = TStaticArray<TStaticArray<FGameplayAttribute, NumAttributes>, NumSlots>;

	/** The attribute "<Slot>_<Parameter>": its name is the two names and a separator. */
	FProperty* FindAttribute(const FString& Slot, const FString& Parameter)
	{
		for (TFieldIterator<FProperty> It(UAttackAttributeSet::StaticClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			const FString Name = It->GetName();
			if (Name.Len() == Slot.Len() + Parameter.Len() + 1 && Name.StartsWith(Slot) && Name.EndsWith(Parameter))
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** Attributes by [slot][parameter], found by property name "<Slot>_<Parameter>". */
	const FTable& GetTable()
	{
		static const FTable Table = []
		{
			FTable Result;
			const UEnum* SlotEnum = StaticEnum<EAttackSlot>();
			const UEnum* AttributeEnum = StaticEnum<EAttackAttribute>();
			for (int32 Slot = 0; Slot < NumSlots; ++Slot)
			{
				for (int32 Index = 0; Index < NumAttributes; ++Index)
				{
					const FString Name = AttributeEnum->GetNameStringByValue(Index);
					FProperty* Property = FindAttribute(SlotEnum->GetNameStringByValue(Slot), Name);
					checkf(Property, TEXT("UAttackAttributeSet is missing attribute %s"), *Name);
					Result[Slot][Index] = FGameplayAttribute(Property);
				}
			}
			return Result;
		}();
		return Table;
	}

	/** Slot and parameter of an attack attribute; false if Attribute is not one. */
	bool Find(const FGameplayAttribute& Attribute, EAttackSlot& OutSlot, EAttackAttribute& OutAttribute)
	{
		const FTable& Table = GetTable();
		for (int32 Slot = 0; Slot < NumSlots; ++Slot)
		{
			for (int32 Index = 0; Index < NumAttributes; ++Index)
			{
				if (Table[Slot][Index] == Attribute)
				{
					OutSlot = static_cast<EAttackSlot>(Slot);
					OutAttribute = static_cast<EAttackAttribute>(Index);
					return true;
				}
			}
		}
		return false;
	}
}

UAttackAttributeSet::UAttackAttributeSet()
{
	using namespace AttackAttributeSetPrivate;
	for (int32 Slot = 0; Slot < NumSlots; ++Slot)
	{
		for (int32 Index = 0; Index < NumAttributes; ++Index)
		{
			FGameplayAttributeData* Data = GetTable()[Slot][Index].GetGameplayAttributeData(this);
			const float Value = GetDefaultValue(static_cast<EAttackAttribute>(Index));
			Data->SetBaseValue(Value);
			Data->SetCurrentValue(Value);
		}
	}
}

float UAttackAttributeSet::GetDefaultValue(const EAttackAttribute Attribute)
{
	return GetDefault<UShootingSettings>()->AttackDefaults.FindRef(Attribute);
}

FGameplayAttribute UAttackAttributeSet::GetAttribute(const EAttackSlot Slot, const EAttackAttribute Attribute)
{
	const int32 Index = static_cast<int32>(Attribute);
	if (Index < 0 || Index >= AttackAttributeSetPrivate::NumAttributes)
	{
		return FGameplayAttribute();
	}
	return AttackAttributeSetPrivate::GetTable()[static_cast<int32>(Slot)][Index];
}

FAttackStats UAttackAttributeSet::ReadStats(const UAbilitySystemComponent& Asc, const EAttackSlot Slot)
{
	return ResolveStats([&Asc, Slot](const EAttackAttribute Attribute)
	{
		return Asc.GetNumericAttribute(GetAttribute(Slot, Attribute));
	});
}

FAttackStats UAttackAttributeSet::ResolveStats(const TFunctionRef<float(EAttackAttribute)> GetValue)
{
	auto Read = [&GetValue](const EAttackAttribute Attribute)
	{
		return ClampValue(Attribute, GetValue(Attribute));
	};

	FAttackStats Stats;
	Stats.FireStartDistance = Read(EAttackAttribute::FireStartDistance);
	Stats.FireEndDistance = FMath::Max(Read(EAttackAttribute::FireEndDistance), Stats.FireStartDistance);
	Stats.PatternScale = Read(EAttackAttribute::PatternScale);
	Stats.ShotsPerBurst = FMath::RoundToInt32(Read(EAttackAttribute::ShotsPerBurst));
	Stats.ShotInterval = Read(EAttackAttribute::ShotInterval);
	Stats.BurstInterval = Read(EAttackAttribute::BurstInterval);
	Stats.ProjectileSpeed = Read(EAttackAttribute::ProjectileSpeed);
	Stats.GravityScale = Read(EAttackAttribute::GravityScale);
	Stats.DamageLoss = Read(EAttackAttribute::DamageLoss);
	Stats.RecoilPitch = Read(EAttackAttribute::RecoilPitch);
	Stats.RecoilYaw = Read(EAttackAttribute::RecoilYaw);
	Stats.SpreadPerShot = Read(EAttackAttribute::SpreadPerShot);
	Stats.SpreadMax = Read(EAttackAttribute::SpreadMax);
	Stats.SpreadRecovery = Read(EAttackAttribute::SpreadRecovery);

	// Damage attributes follow the order of ShootingTags::GetDamageTypes().
	const TConstArrayView<FGameplayTag> DamageTypes = ShootingTags::GetDamageTypes();
	for (int32 TypeIndex = 0; TypeIndex < DamageTypes.Num(); ++TypeIndex)
	{
		const float Amount = Read(static_cast<EAttackAttribute>(static_cast<int32>(EAttackAttribute::DamagePhysical) + TypeIndex));
		if (Amount > 0.f)
		{
			Stats.Damage.Amounts.Add(DamageTypes[TypeIndex], Amount);
		}
	}
	return Stats;
}

float UAttackAttributeSet::ClampValue(const EAttackAttribute Attribute, const float Value)
{
	switch (Attribute)
	{
	case EAttackAttribute::ShotsPerBurst:
		return FMath::Max(FMath::RoundToFloat(Value), 1.f);
	case EAttackAttribute::DamageLoss:
		return FMath::Clamp(Value, 0.f, 1.f);
	case EAttackAttribute::ProjectileSpeed:
		return FMath::Max(Value, 1.f);
	case EAttackAttribute::GravityScale:
		return Value;
	default:
		return FMath::Max(Value, 0.f);
	}
}

void UAttackAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	ClampAttribute(Attribute, NewValue);
}

void UAttackAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	ClampAttribute(Attribute, NewValue);
}

void UAttackAttributeSet::ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const
{
	EAttackSlot Slot;
	EAttackAttribute Parameter;
	if (AttackAttributeSetPrivate::Find(Attribute, Slot, Parameter))
	{
		NewValue = ClampValue(Parameter, NewValue);
	}
}

void UAttackAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

#define TS_REP_ATTACK_ATTRIBUTE(Name) \
	DOREPLIFETIME_CONDITION_NOTIFY(UAttackAttributeSet, Primary_##Name, COND_None, REPNOTIFY_Always); \
	DOREPLIFETIME_CONDITION_NOTIFY(UAttackAttributeSet, Alternate_##Name, COND_None, REPNOTIFY_Always);

	TS_REP_ATTACK_ATTRIBUTE(FireStartDistance)
	TS_REP_ATTACK_ATTRIBUTE(FireEndDistance)
	TS_REP_ATTACK_ATTRIBUTE(PatternScale)
	TS_REP_ATTACK_ATTRIBUTE(ShotsPerBurst)
	TS_REP_ATTACK_ATTRIBUTE(ShotInterval)
	TS_REP_ATTACK_ATTRIBUTE(BurstInterval)
	TS_REP_ATTACK_ATTRIBUTE(ProjectileSpeed)
	TS_REP_ATTACK_ATTRIBUTE(GravityScale)
	TS_REP_ATTACK_ATTRIBUTE(DamageLoss)
	TS_REP_ATTACK_ATTRIBUTE(RecoilPitch)
	TS_REP_ATTACK_ATTRIBUTE(RecoilYaw)
	TS_REP_ATTACK_ATTRIBUTE(SpreadPerShot)
	TS_REP_ATTACK_ATTRIBUTE(SpreadMax)
	TS_REP_ATTACK_ATTRIBUTE(SpreadRecovery)
	TS_REP_ATTACK_ATTRIBUTE(DamagePhysical)
	TS_REP_ATTACK_ATTRIBUTE(DamageAcid)
	TS_REP_ATTACK_ATTRIBUTE(DamageElectric)
	TS_REP_ATTACK_ATTRIBUTE(DamagePlasma)
	TS_REP_ATTACK_ATTRIBUTE(DamageIce)
	TS_REP_ATTACK_ATTRIBUTE(DamageRadiation)

#undef TS_REP_ATTACK_ATTRIBUTE
}
