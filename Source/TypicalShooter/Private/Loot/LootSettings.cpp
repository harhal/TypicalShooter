#include "Loot/LootSettings.h"

#include "Difficulty/DifficultyLevelSettings.h"

float ULootSettings::GetLevelMultiplier(const int32 Level) const
{
	const FRichCurve* Curve = LevelMultiplier.GetRichCurveConst();
	if (!Curve || Curve->GetNumKeys() == 0)
	{
		return 1.f;
	}
	return Curve->Eval(static_cast<float>(DifficultyLevel::Clamp(Level)));
}
