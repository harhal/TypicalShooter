#include "LevelGen/Rooms/LevelLayoutProfile.h"

#include "Content/ProblemText.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomShapes.h"
#include "Misc/DataValidation.h"

namespace LevelLayoutProfilesImpl
{
	/** A compact core of CellCount free cells. */
	FLevelArenaCoreOption MakePlainCore(const int32 CellCount)
	{
		FRandomStream Random(0);
		FLevelArenaCoreOption Core;
		Core.Entry = 0;
		Core.Weight = 1.f;
		for (const FLevelCell& Cell : LevelRoomShapes::GrowRoom(FLevelCell(), CellCount, true, [](const FLevelCell&) { return true; }, Random))
		{
			Core.Cells.Add({Cell.Hex, ELevelTileCellRole::Free});
		}
		return Core;
	}
}

TArray<FString> LevelLayoutProfiles::Check(const ULevelLayoutProfile& Profile)
{
	FLevelRoomsParams Params = Profile.Rooms;
	// The heights come from the biome, unknown here: all of them.
	Params.BigArenaStyles = {{ELevelRoomHeight::OneLayer, 1.f}, {ELevelRoomHeight::Tall, 1.f}, {ELevelRoomHeight::TwoLayer, 1.f}};
	// So does the boss arena's core (ArenaCores R1): one as large as the largest big arena.
	Params.BossArenaCores = {LevelLayoutProfilesImpl::MakePlainCore(Params.BigArenaSize.Max)};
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
