#include "LevelGen/Rooms/LevelLayoutProfile.h"

#include "Content/ProblemText.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "Misc/DataValidation.h"

TArray<FString> LevelLayoutProfiles::Check(const ULevelLayoutProfile& Profile)
{
	FLevelRoomsParams Params = Profile.Rooms;
	// The heights come from the biome, unknown here: all of them.
	Params.BigArenaHeights = {{ELevelRoomHeight::OneLayer, 1.f}, {ELevelRoomHeight::Tall, 1.f}, {ELevelRoomHeight::TwoLayer, 1.f}};
	// So does the boss arena's size (BossArena R6): as large as the big ones.
	Params.BossArenaSize = Params.BigArenaSize;
	const int32 MaxAttempts = GetDefault<ULevelGenSettings>()->MaxAttempts;
	TArray<FString> Problems;
	for (int32 Index = 0; Index < ULevelGenSettings::Get().ProfileCheckSeeds; ++Index)
	{
		// Attempts take the following seeds: ranges apart.
		const int32 Seed = 1 + Index * MaxAttempts;
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, MaxAttempts, Layout))
		{
			Problems.Add(PROBLEM_TEXT(TEXT("No level fits on seeds %d-%d"), Seed, Seed + MaxAttempts - 1));
		}
	}
	return Problems;
}

#if WITH_EDITOR
EDataValidationResult ULevelLayoutProfile::IsDataValid(FDataValidationContext& Context) const
{
	const TArray<FString> Problems = LevelLayoutProfiles::Check(*this);
	for (const FString& Problem : Problems)
	{
		Context.AddError(FText::FromString(Problem));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Problems.IsEmpty() ? EDataValidationResult::Valid : EDataValidationResult::Invalid);
}
#endif
