#include "BalanceLab/BalanceDefence.h"

#include "Stats/CharacterStats.h"

namespace BalanceDefencePrivate
{
	/** A shield holds at least a frame, so raising it always takes time. */
	constexpr float MinDuration = 1.f / 60.f;
}

FBalanceDefence::FBalanceDefence(const float Armor, const TOptional<FShieldSnapshot>& InShield)
	: DamageShare(1.f - CharacterStats::ArmorReduction(Armor))
	, Shield(InShield)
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
	while (NextChange <= Time)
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

void FBalanceDefence::Lower(const float Time)
{
	bUp = false;
	// The cooldown starts when the shield goes down (receiver abilities R17).
	NextChange = Time + FMath::Max(Shield->Cooldown, 0.f);
}
