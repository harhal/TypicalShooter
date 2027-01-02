#include "LevelGen/Rooms/LevelEncounter.h"

#include "Difficulty/DifficultyLevelSettings.h"
#include "Enemies/EnemyCharacter.h"
#include "Misc/DataValidation.h"
#include "Recycling/RecyclingStationType.h"

float ULevelEncounter::GetWaveBudget(const int32 Level) const
{
	const FRichCurve* Budget = WaveBudget.GetRichCurveConst();
	return Budget && Budget->GetNumKeys() > 0 ? Budget->Eval(static_cast<float>(DifficultyLevel::Clamp(Level))) : 1.f;
}

#if WITH_EDITOR
EDataValidationResult ULevelEncounter::IsDataValid(FDataValidationContext& Context) const
{
	const uint32 ErrorsBefore = Context.GetNumErrors();
	if (!Enemies.ContainsByPredicate([](const FLevelEncounterEnemy& Enemy) { return Enemy.EnemyClass && Enemy.Weight > 0.f && Enemy.EnemyClass.GetDefaultObject()->bFightsInGroup; }))
	{
		Context.AddError(INVTEXT("No enemy to field that fights in the group"));
	}
	if (Enemies.ContainsByPredicate([](const FLevelEncounterEnemy& Enemy) { return Enemy.EnemyClass && Enemy.MaxAlive <= 0 && !Enemy.EnemyClass.GetDefaultObject()->bFightsInGroup; }))
	{
		Context.AddError(INVTEXT("Enemies has one that does not fight in the group, no wave waits for its death: it needs Max Alive, or belongs to Companions"));
	}
	if (Companions.ContainsByPredicate([](const FLevelEncounterCompanion& Companion) { return !Companion.EnemyClass || Companion.EnemyClass.GetDefaultObject()->bFightsInGroup; }))
	{
		Context.AddError(INVTEXT("A companion needs a class that does not fight in the group (Fights In Group off)"));
	}
	if (Stations.Contains(nullptr))
	{
		Context.AddError(INVTEXT("Stations has an empty entry"));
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
