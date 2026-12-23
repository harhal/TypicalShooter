#include "Difficulty/DifficultyLevelSettings.h"

int32 DifficultyLevel::GetMax()
{
	return FMath::Max(GetDefault<UDifficultyLevelSettings>()->MaxLevel, 1);
}

int32 DifficultyLevel::Clamp(const int32 Level)
{
	return FMath::Clamp(Level, 1, GetMax());
}
