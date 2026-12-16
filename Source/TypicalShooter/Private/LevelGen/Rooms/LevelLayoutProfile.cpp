#include "LevelGen/Rooms/LevelLayoutProfile.h"

#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "Misc/DataValidation.h"

namespace LevelLayoutProfilesImpl
{
	constexpr int32 CheckedSeeds = 5;
}

TArray<FString> LevelLayoutProfiles::Check(const ULevelLayoutProfile& Profile)
{
	FLevelRoomsParams Params = Profile.Rooms;
	// The heights come from the biome, unknown here: all of them.
	Params.BigArenaHeights = {{ELevelRoomHeight::OneLayer, 1.f}, {ELevelRoomHeight::Tall, 1.f}, {ELevelRoomHeight::TwoLayer, 1.f}};
	const int32 MaxAttempts = GetDefault<ULevelGenSettings>()->MaxAttempts;
	TArray<FString> Problems;
	for (int32 Index = 0; Index < LevelLayoutProfilesImpl::CheckedSeeds; ++Index)
	{
		// Attempts take the following seeds: ranges apart.
		const int32 Seed = 1 + Index * MaxAttempts;
		FLevelRoomLayout Layout;
		if (!LevelRooms::Generate(Params, Seed, MaxAttempts, Layout))
		{
			Problems.Add(FString::Printf(TEXT("No level fits on seeds %d-%d"), Seed, Seed + MaxAttempts - 1));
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
