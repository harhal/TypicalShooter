#include "LevelGen/Rooms/Puzzles/ArenaPuzzleRoll.h"

#include "LevelGen/Rooms/LevelRoomLayout.h"

namespace ArenaPuzzleRollImpl
{
	EArenaPuzzleKind PickKind(const TArray<FArenaPuzzleKindWeight>& Kinds, const float Roll01)
	{
		float Total = 0.f;
		for (const FArenaPuzzleKindWeight& Entry : Kinds)
		{
			Total += FMath::Max(Entry.Weight, 0.f);
		}
		float Remaining = Roll01 * Total;
		for (const FArenaPuzzleKindWeight& Entry : Kinds)
		{
			const float Weight = FMath::Max(Entry.Weight, 0.f);
			if (Weight > 0.f && Remaining < Weight)
			{
				return Entry.Kind;
			}
			Remaining -= Weight;
		}
		for (int32 Index = Kinds.Num() - 1; Index >= 0; --Index)
		{
			if (Kinds[Index].Weight > 0.f)
			{
				return Kinds[Index].Kind; // Roll01 * Total rounding up to Total
			}
		}
		return EArenaPuzzleKind::PressButton;
	}

	int32 PickCount(const FArenaPuzzleRollParams& Params, const EArenaPuzzleKind Kind, const float Roll01)
	{
		if (ArenaPuzzles::IsSingle(Kind))
		{
			return 1;
		}
		const bool bMechanisms = ArenaPuzzles::GetTriggerKind(Kind) == EArenaTriggerKind::Mechanism;
		const int32 Min = FMath::Max(1, bMechanisms ? Params.MinMechanisms : Params.MinTriggers);
		const int32 Max = FMath::Max(Min, bMechanisms ? Params.MaxMechanisms : Params.MaxTriggers);
		return FMath::Min(Min + FMath::FloorToInt32(Roll01 * (Max - Min + 1)), Max);
	}

	EArenaPuzzleFollowUp PickFollowUp(const FArenaPuzzleChances& Chances, const bool bAllowBoss, const float Roll01)
	{
		const float Boss = bAllowBoss ? FMath::Clamp(Chances.BossChance, 0.f, 1.f) : 0.f;
		if (Roll01 < Boss)
		{
			return EArenaPuzzleFollowUp::Boss;
		}
		return Roll01 < Boss + FMath::Clamp(Chances.WaveChance, 0.f, 1.f) ? EArenaPuzzleFollowUp::Wave : EArenaPuzzleFollowUp::None;
	}
}

namespace ArenaPuzzleRollDefaults
{
	FArenaPuzzleChances MakeChances(const float Wave, const float Boss)
	{
		using K = EArenaPuzzleKind;
		FArenaPuzzleChances Chances;
		Chances.Kinds = {
			{ K::PressButton, 3.f }, { K::DestroyObject, 3.f }, { K::HitTarget, 3.f }, { K::PressAllButtons, 2.f },
			{ K::DestroyAllObjects, 1.5f }, { K::HitAllTargetsTimed, 1.5f }, { K::PressAllButtonsTimed, 1.f },
			{ K::PowerMechanisms, 1.5f },
		};
		Chances.WaveChance = Wave;
		Chances.BossChance = Boss;
		return Chances;
	}
}

FArenaPuzzleRollParams::FArenaPuzzleRollParams()
	: UpgradedReward(ArenaPuzzleRollDefaults::MakeChances(0.3f, 0.1f))
	, RewardRoom(ArenaPuzzleRollDefaults::MakeChances(0.3f, 0.15f))
	, BonusElevator(ArenaPuzzleRollDefaults::MakeChances(0.3f, 0.f))
{
}

const FArenaPuzzleChances& FArenaPuzzleRollParams::GetChances(const ELevelRewardKind Reward) const
{
	switch (Reward)
	{
	case ELevelRewardKind::RewardRoom: return RewardRoom;
	case ELevelRewardKind::Elevator: return BonusElevator;
	default: return UpgradedReward;
	}
}

FArenaPuzzleSpec ArenaPuzzles::Roll(const FArenaPuzzleRollParams& Params, const ELevelRewardKind Reward, FRandomStream& Random)
{
	const FArenaPuzzleChances& Chances = Params.GetChances(Reward);
	const float KindRoll = Random.FRand();
	const float CountRoll = Random.FRand();
	const float FollowUpRoll = Random.FRand();

	FArenaPuzzleSpec Spec;
	Spec.Kind = ArenaPuzzleRollImpl::PickKind(Chances.Kinds, KindRoll);
	Spec.TriggerCount = ArenaPuzzleRollImpl::PickCount(Params, Spec.Kind, CountRoll);
	Spec.TimeLimit = IsTimed(Spec.Kind) ? Spec.TriggerCount * Params.TimePerTrigger : 0.f;
	Spec.FollowUp = ArenaPuzzleRollImpl::PickFollowUp(Chances, Reward != ELevelRewardKind::Elevator, FollowUpRoll);
	return Spec;
}
