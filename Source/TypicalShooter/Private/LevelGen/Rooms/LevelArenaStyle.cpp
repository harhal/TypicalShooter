#include "LevelGen/Rooms/LevelArenaStyle.h"

#include "LevelGen/Tiles/LevelTileStyle.h"

namespace LevelArenaStyleDefaults
{
	/** Wave budget: 3 at level 1, 12 at level 100, linear. */
	constexpr float BudgetAtMinLevel = 3.f;
	constexpr float BudgetAtMaxLevel = 12.f;
}

ULevelArenaStyle::ULevelArenaStyle()
{
	FRichCurve* Budget = WaveBudget.GetRichCurve();
	Budget->SetKeyInterpMode(Budget->AddKey(1.f, LevelArenaStyleDefaults::BudgetAtMinLevel), RCIM_Linear);
	Budget->SetKeyInterpMode(Budget->AddKey(100.f, LevelArenaStyleDefaults::BudgetAtMaxLevel), RCIM_Linear);
}

float ULevelArenaStyle::GetWaveBudget(const int32 Level) const
{
	const FRichCurve* Budget = WaveBudget.GetRichCurveConst();
	return Budget && Budget->GetNumKeys() > 0 ? Budget->Eval(static_cast<float>(FMath::Clamp(Level, 1, 100))) : 1.f;
}

const FLevelVisualTheme& ULevelArenaStyle::GetTheme() const
{
	return TileStyle ? TileStyle->Theme : Theme;
}
