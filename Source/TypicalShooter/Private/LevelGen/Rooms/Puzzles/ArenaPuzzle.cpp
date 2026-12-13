#include "LevelGen/Rooms/Puzzles/ArenaPuzzle.h"

namespace ArenaPuzzleData
{
	struct FKindInfo
	{
		EArenaTriggerKind Trigger;
		EArenaPuzzleDifficulty Difficulty;
		bool bTimed;
		bool bSingle;
	};

	/** Indexed by EArenaPuzzleKind (ArenaPuzzles R3). */
	const FKindInfo Kinds[ArenaPuzzles::NumKinds] = {
		{ EArenaTriggerKind::Button, EArenaPuzzleDifficulty::VeryEasy, false, true },        // PressButton
		{ EArenaTriggerKind::Destructible, EArenaPuzzleDifficulty::VeryEasy, false, true },  // DestroyObject
		{ EArenaTriggerKind::Target, EArenaPuzzleDifficulty::VeryEasy, false, true },        // HitTarget
		{ EArenaTriggerKind::Button, EArenaPuzzleDifficulty::Easy, false, false },           // PressAllButtons
		{ EArenaTriggerKind::Destructible, EArenaPuzzleDifficulty::Medium, false, false },   // DestroyAllObjects
		{ EArenaTriggerKind::Target, EArenaPuzzleDifficulty::Medium, true, false },          // HitAllTargetsTimed
		{ EArenaTriggerKind::Button, EArenaPuzzleDifficulty::Hard, true, false },            // PressAllButtonsTimed
		{ EArenaTriggerKind::Mechanism, EArenaPuzzleDifficulty::Medium, false, false },      // PowerMechanisms
	};

	const FKindInfo& Get(const EArenaPuzzleKind Kind)
	{
		return Kinds[FMath::Clamp(static_cast<int32>(Kind), 0, ArenaPuzzles::NumKinds - 1)];
	}

	int32 DifficultyBonus(const EArenaPuzzleDifficulty Difficulty)
	{
		switch (Difficulty)
		{
		case EArenaPuzzleDifficulty::Medium: return 1;
		case EArenaPuzzleDifficulty::Hard: return 2;
		default: return 0;
		}
	}

	int32 FollowUpBonus(const EArenaPuzzleFollowUp FollowUp)
	{
		switch (FollowUp)
		{
		case EArenaPuzzleFollowUp::Wave: return 1;
		case EArenaPuzzleFollowUp::Boss: return 2;
		default: return 0;
		}
	}
}

EArenaTriggerKind ArenaPuzzles::GetTriggerKind(const EArenaPuzzleKind Kind)
{
	return ArenaPuzzleData::Get(Kind).Trigger;
}

EArenaPuzzleDifficulty ArenaPuzzles::GetDifficulty(const EArenaPuzzleKind Kind)
{
	return ArenaPuzzleData::Get(Kind).Difficulty;
}

bool ArenaPuzzles::IsTimed(const EArenaPuzzleKind Kind)
{
	return ArenaPuzzleData::Get(Kind).bTimed;
}

bool ArenaPuzzles::HasNoTriggers(const FArenaPuzzleSpec& Spec)
{
	return GetTriggerKind(Spec.Kind) != EArenaTriggerKind::Mechanism && Spec.TriggerCount <= 0;
}

bool ArenaPuzzles::IsSingle(const EArenaPuzzleKind Kind)
{
	return ArenaPuzzleData::Get(Kind).bSingle;
}

EArenaPuzzleKind ArenaPuzzles::WithoutButtons(const EArenaPuzzleKind Kind, const int32 Variant)
{
	switch (Kind)
	{
	case EArenaPuzzleKind::PressButton:
		return Variant % 2 == 0 ? EArenaPuzzleKind::HitTarget : EArenaPuzzleKind::DestroyObject;
	case EArenaPuzzleKind::PressAllButtons: return EArenaPuzzleKind::DestroyAllObjects;
	case EArenaPuzzleKind::PressAllButtonsTimed: return EArenaPuzzleKind::HitAllTargetsTimed;
	default: return Kind;
	}
}

int32 ArenaPuzzles::GetRewardStep(const EArenaPuzzleKind Kind, const EArenaPuzzleFollowUp FollowUp)
{
	return 1 + ArenaPuzzleData::DifficultyBonus(GetDifficulty(Kind)) + ArenaPuzzleData::FollowUpBonus(FollowUp);
}

int32 ArenaPuzzles::GetRewardQuality(const int32 BaseQuality, const EArenaPuzzleKind Kind, const EArenaPuzzleFollowUp FollowUp, const int32 MaxQuality)
{
	return FMath::Min(BaseQuality + GetRewardStep(Kind, FollowUp), FMath::Max(BaseQuality, MaxQuality));
}
