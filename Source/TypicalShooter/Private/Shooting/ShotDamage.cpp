#include "Shooting/ShotDamage.h"

#include "Shooting/ShootingTags.h"

#include "GameFramework/Actor.h"
#include "UObject/CoreNet.h"

float FShotDamage::Get(const FGameplayTag& Type) const
{
	const float* Amount = Amounts.Find(Type);
	return Amount ? *Amount : 0.f;
}

float FShotDamage::GetTotal() const
{
	float Total = 0.f;
	for (const TPair<FGameplayTag, float>& Pair : Amounts)
	{
		Total += Pair.Value;
	}
	return Total;
}

bool FShotDamage::HasDamage() const
{
	for (const TPair<FGameplayTag, float>& Pair : Amounts)
	{
		if (Pair.Value > 0.f)
		{
			return true;
		}
	}
	return false;
}

void FShotDamage::Scale(const float Factor)
{
	const float SafeFactor = FMath::Max(0.f, Factor);
	for (TPair<FGameplayTag, float>& Pair : Amounts)
	{
		Pair.Value *= SafeFactor;
	}
}

float FShotDamage::TakeOff(const float Room)
{
	const float Total = GetTotal();
	if (Total <= 0.f || Room <= 0.f)
	{
		return 0.f;
	}
	const float Taken = FMath::Min(Total, Room);
	Scale(1.f - Taken / Total);
	return Taken;
}

bool FShotDamage::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	bOutSuccess = true;
	uint32 Num = Ar.IsSaving() ? static_cast<uint32>(Amounts.Num()) : 0;
	Ar.SerializeIntPacked(Num);
	if (Ar.IsLoading())
	{
		Amounts.Reset();
		if (Num > static_cast<uint32>(ShootingTags::GetDamageTypes().Num())) // a corrupt stream
		{
			Ar.SetError();
			bOutSuccess = false;
			return true;
		}
		for (uint32 Index = 0; Index < Num && !Ar.IsError(); ++Index)
		{
			FGameplayTag Type;
			bool bTagSuccess = true;
			Type.NetSerialize(Ar, Map, bTagSuccess);
			float Amount = 0.f;
			Ar << Amount;
			bOutSuccess &= bTagSuccess;
			Amounts.Add(Type, Amount);
		}
	}
	else
	{
		for (TPair<FGameplayTag, float>& Pair : Amounts)
		{
			bool bTagSuccess = true;
			Pair.Key.NetSerialize(Ar, Map, bTagSuccess);
			Ar << Pair.Value;
			bOutSuccess &= bTagSuccess;
		}
	}

	bool bTagsSuccess = true;
	Tags.NetSerialize(Ar, Map, bTagsSuccess);
	bOutSuccess &= bTagsSuccess;

	if (Map)
	{
		UObject* InstigatorObject = Ar.IsSaving() ? Instigator.Get() : nullptr;
		bOutSuccess &= Map->SerializeObject(Ar, AActor::StaticClass(), InstigatorObject);
		if (Ar.IsLoading())
		{
			Instigator = Cast<AActor>(InstigatorObject);
		}
	}
	bOutSuccess &= !Ar.IsError();
	return true;
}
