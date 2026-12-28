#include "BalanceLab/BalanceDefence.h"

#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"
#include "Stats/CharacterStats.h"

FBalanceDefence::FBalanceDefence(const FBalanceSetupStats& Setup, const bool bUseShield, const bool bInPaidRaises)
	: DamageShare(1.f - CharacterStats::ArmorReduction(Setup.Bonuses.Get(ECharacterStat::Armor)))
	, bPaidRaises(bInPaidRaises)
{
	if (bUseShield)
	{
		Shield = Setup.Shield;
		ItemShield = Setup.ItemShield;
	}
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
	if (ItemShield.IsSet())
	{
		ItemShield->Absorb(Time, Passed);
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
			// A shield holds at least a frame, so raising it always takes time.
			NextChange += FMath::Max(Shield->Duration, UBalanceLabSettings::Get().GetFrameTime());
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
