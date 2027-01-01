#include "LevelGen/Rooms/LevelEncounter.h"

#include "Difficulty/DifficultyLevelSettings.h"
#include "Enemies/EnemyCharacter.h"
#include "Misc/DataValidation.h"

float ULevelEncounter::GetWaveBudget(const int32 Level) const
{
	const FRichCurve* Budget = WaveBudget.GetRichCurveConst();
	return Budget && Budget->GetNumKeys() > 0 ? Budget->Eval(static_cast<float>(DifficultyLevel::Clamp(Level))) : 1.f;
}

#if WITH_EDITOR
EDataValidationResult ULevelEncounter::IsDataValid(FDataValidationContext& Context) const
{
	const uint32 ErrorsBefore = Context.GetNumErrors();
	if (!Enemies.ContainsByPredicate([](const FLevelEncounterEnemy& Enemy) { return Enemy.EnemyClass && Enemy.Weight > 0.f; }))
	{
		Context.AddError(INVTEXT("No enemy to field"));
	}
	if (Enemies.ContainsByPredicate([](const FLevelEncounterEnemy& Enemy) { return Enemy.EnemyClass && !Enemy.EnemyClass.GetDefaultObject()->bFightsInGroup; }))
	{
		Context.AddError(INVTEXT("Enemies has one that does not fight in the group: it belongs to Companions"));
	}
	if (Companions.ContainsByPredicate([](const FLevelEncounterCompanion& Companion) { return !Companion.EnemyClass || Companion.EnemyClass.GetDefaultObject()->bFightsInGroup; }))
	{
		Context.AddError(INVTEXT("A companion needs a class that does not fight in the group (Fights In Group off)"));
	}
	const FRichCurve* Budget = WaveBudget.GetRichCurveConst();
	if (!Budget || Budget->GetNumKeys() == 0)
	{
		Context.AddError(INVTEXT("Wave Budget is empty"));
	}
	if (MaxWaves < MinWaves)
	{
		Context.AddError(INVTEXT("Max Waves is below Min Waves"));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > ErrorsBefore ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
