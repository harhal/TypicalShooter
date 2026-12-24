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

	int32 FollowUpEffort(const EArenaPuzzleFollowUp FollowUp, const FArenaPuzzleEfforts& Extra)
	{
		switch (FollowUp)
		{
		case EArenaPuzzleFollowUp::Wave: return Extra.Wave;
		case EArenaPuzzleFollowUp::Boss: return Extra.Boss;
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
	return Spec.TriggerCount <= 0;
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
		return (Variant & 1) == 0 ? EArenaPuzzleKind::HitTarget : EArenaPuzzleKind::DestroyObject;
	case EArenaPuzzleKind::PressAllButtons: return EArenaPuzzleKind::DestroyAllObjects;
	case EArenaPuzzleKind::PressAllButtonsTimed: return EArenaPuzzleKind::HitAllTargetsTimed;
	default: return Kind;
	}
}

int32 ArenaPuzzles::GetEffort(const FArenaPuzzleSpec& Spec, const FArenaPuzzleEfforts& Extra)
{
	return Spec.TriggerEffort + (Spec.TriggerCount > 1 ? Extra.Several : 0) + (IsTimed(Spec.Kind) ? Extra.Timed : 0)
		+ ArenaPuzzleData::FollowUpEffort(Spec.FollowUp, Extra);
}
