#include "BalanceLab/BalancePower.h"

#include "BalanceLab/BalanceLabSettings.h"
#include "Math/UnitConversion.h"

FBalancePower::FBalancePower(const FBalanceSupply& InSupply, const float InMaxHealth)
	: Supply(InSupply)
	, MaxHealth(InMaxHealth)
	, NumBatteries(InSupply.NumBatteries)
	, NumSouls(InSupply.NumSouls)
{
	for (const FPowerSourceParams& Source : Supply.Sources)
	{
		States.AddDefaulted_GetRef().Charge = Source.Capacity;
	}
}

bool FBalancePower::IsWorking(const int32 Source) const
{
	return !Supply.Sources[Source].UsesCharge() || States[Source].Charge > 0;
}

bool FBalancePower::TryCharge(const EReceiverSlot Slot)
{
	const FBalanceSupply::FReceiver* Receiver = Supply.Receivers.Find(Slot);
	if (!Receiver)
	{
		return true;
	}
	int32 Power = 0;
	for (const int32 Source : Receiver->Sources)
	{
		Power += IsWorking(Source) ? Supply.Sources[Source].Power : 0;
	}
	if (Power < Receiver->RequiredPower)
	{
		return false;
	}
	// Every working source feeding it pays 1 (power sources R8).
	for (const int32 Source : Receiver->Sources)
	{
		if (Supply.Sources[Source].UsesCharge() && IsWorking(Source))
		{
			--States[Source].Charge;
		}
	}
	return true;
}

void FBalancePower::Update(const float Time, float& DamageTaken)
{
	for (int32 Index = 0; Index < States.Num(); ++Index)
	{
		const FPowerSourceParams& Source = Supply.Sources[Index];
		FSourceState& State = States[Index];
		if (State.RefillEnd <= Time)
		{
			State.Charge = Source.Capacity;
			State.RefillEnd = UE_BIG_NUMBER;
		}
		const bool bRefilling = State.RefillEnd < UE_BIG_NUMBER;
		if (!IsWorking(Index) && !bRefilling && TryTakeResource(Source, DamageTaken))
		{
			State.RefillEnd = Time + FMath::Max(Source.RefillTime, UBalanceLabSettings::Get().GetFrameTime()); // no time = the next frame
		}
	}
}

bool FBalancePower::TryTakeResource(const FPowerSourceParams& Source, float& DamageTaken)
{
	switch (Source.Refill)
	{
	case EPowerSourceRefill::Pain:
	{
		const float Cost = MaxHealth * FUnitConversion::Convert(Source.HealthCostPercent, EUnit::Percentage, EUnit::Multiplier);
		const bool bDead = DamageTaken >= MaxHealth;
		if (!bDead && MaxHealth - DamageTaken - Cost <= 0.f)
		{
			return false;
		}
		DamageTaken += Cost;
		HealthPaid += Cost;
		return true;
	}
	case EPowerSourceRefill::Battery:
	case EPowerSourceRefill::Soul:
	{
		int32& Stock = Source.Refill == EPowerSourceRefill::Battery ? NumBatteries : NumSouls;
		const int32 Price = FMath::Max(Source.ItemsPerRefill, 1);
		if (Stock < Price)
		{
			return false;
		}
		Stock -= Price;
		return true;
	}
	default:
		return false;
	}
}

float FBalancePower::GetNextRefillTime() const
{
	float Next = UE_BIG_NUMBER;
	for (const FSourceState& State : States)
	{
		Next = FMath::Min(Next, State.RefillEnd);
	}
	return Next;
}
