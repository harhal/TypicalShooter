#include "BalanceLab/BalanceDefence.h"

#include "Stats/CharacterStats.h"

namespace BalanceDefencePrivate
{
	/** A shield holds at least a frame, so raising it always takes time. */
	constexpr float MinDuration = 1.f / 60.f;
}

FBalanceDefence::FBalanceDefence(const float Armor, const TOptional<FShieldSnapshot>& InShield, const bool bInPaidRaises)
	: DamageShare(1.f - CharacterStats::ArmorReduction(Armor))
	, Shield(InShield)
	, bPaidRaises(bInPaidRaises)
{
}

float FBalanceDefence::TakeHit(const float Time, const FShotDamage& Damage)
{
	FShotDamage Passed = Damage;
	if (Shield.IsSet())
	{
		Advance(Time);
		const FShieldBehavior* Behavior = bUp ? Shield->Behavior.GetPtr<FShieldBehavior>() : nullptr;
		if (Behavior)
		{
			Behavior->Absorb(Passed, Capacity);
			if (Capacity <= 0.f)
			{
				Lower(Time);
			}
		}
	}
	return Passed.GetTotal() * DamageShare;
}

void FBalanceDefence::Rest(const float From, const float Until)
{
	if (Shield.IsSet())
	{
		Advance(From);
		RestUntil = Until;
	}
}

void FBalanceDefence::Advance(const float Time)
{
	while (Shield.IsSet() && NextChange <= Time && !NeedsCharge(Time))
	{
		if (bUp)
		{
			Lower(NextChange);
		}
		else if (NextChange < RestUntil)
		{
			NextChange = RestUntil;
		}
		else
		{
			bUp = true;
			Capacity = Shield->Capacity;
			NextChange += FMath::Max(Shield->Duration, BalanceDefencePrivate::MinDuration);
		}
	}
}

bool FBalanceDefence::NeedsCharge(const float Time) const
{
	return Shield.IsSet() && !bUp && !bCharged && NextChange <= Time;
}

void FBalanceDefence::Charge(const float Time)
{
	bCharged = true;
	NextChange = FMath::Max(NextChange, Time);
}

float FBalanceDefence::GetNextChangeTime(const float Time) const
{
	return Shield.IsSet() && !NeedsCharge(Time) ? NextChange : UE_BIG_NUMBER;
}

void FBalanceDefence::Lower(const float Time)
{
	bUp = false;
	bCharged = !bPaidRaises;
	// The cooldown starts when the shield goes down (receiver abilities R17).
	NextChange = Time + FMath::Max(Shield->Cooldown, 0.f);
}
