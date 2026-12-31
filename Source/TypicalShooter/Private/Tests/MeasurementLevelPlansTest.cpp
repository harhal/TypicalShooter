// Not a check but a measurement (ArenaCores R11), outside the TypicalShooter. suites: how often a seed gives no level and how
// long one seed takes, for every level and biome of the run. The numbers go to Docs/Features/ArenaCores.md. Run it with:
//   UnrealEditor-Cmd.exe <uproject> "-ExecCmds=Automation RunTests TypicalShooterMeasurements.LevelPlans;Quit" -unattended -nopause -NullRHI

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/LevelGenSettings.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "LevelGen/Rooms/LevelRoomGenerator.h"
#include "LevelGen/Rooms/LevelRoomStyles.h"
#include "Logging/LogScopedVerbosityOverride.h"
#include "Tests/RunContentTestFixture.h"

namespace MeasurementLevelPlansTest
{
	constexpr int32 SeedCount = 400;

	struct FMeasured
	{
		int32 Rejected = 0;
		/** Starting seeds whose MaxAttempts seeds in a row are all rejected: the game would have no level. */
		int32 NoLevel = 0;
		int32 LostSmallArenas = 0;
		int32 ArenaCells = 0;
		int32 Arenas = 0;
		double Seconds = 0.0;
		double Longest = 0.0;

		void Add(const FMeasured& Other)
		{
			Rejected += Other.Rejected;
			NoLevel += Other.NoLevel;
			LostSmallArenas += Other.LostSmallArenas;
			ArenaCells += Other.ArenaCells;
			Arenas += Other.Arenas;
			Seconds += Other.Seconds;
			Longest = FMath::Max(Longest, Other.Longest);
		}

		FString ToString(const int32 Seeds) const
		{
			const int32 Levels = FMath::Max(1, Seeds - Rejected);
			return FString::Printf(TEXT("rejected %.1f%%, no level %.2f%%, %.2f ms per seed (longest %.1f), %.2f small arenas lost per level, %.1f cells per arena"),
				100.0 * Rejected / Seeds, 100.0 * NoLevel / Seeds, 1000.0 * Seconds / Seeds, 1000.0 * Longest,
				static_cast<double>(LostSmallArenas) / Levels, static_cast<double>(ArenaCells) / FMath::Max(1, Arenas));
		}
	};

	void CountArenas(const FLevelRoomLayout& Layout, const int32 AskedSmallArenas, FMeasured& Result)
	{
		int32 Small = 0;
		for (const FLevelBlock& Block : Layout.Blocks)
		{
			Small += Block.Kind == ELevelRoomKind::SmallArena ? 1 : 0;
			Result.Arenas += Block.IsArena() ? 1 : 0;
			Result.ArenaCells += Block.IsArena() ? Block.Cells.Num() : 0;
		}
		Result.LostSmallArenas += FMath::Max(0, AskedSmallArenas - Small);
	}

	FMeasured Measure(const FLevelRoomsParams& Params, const int32 MaxAttempts)
	{
		FMeasured Result;
		int32 InARow = 0;
		// The tail lets the last starting seeds have all their attempts.
		for (int32 Index = 0; Index < SeedCount + MaxAttempts - 1; ++Index)
		{
			FLevelRoomLayout Layout;
			const double Start = FPlatformTime::Seconds();
			const bool bLevel = LevelRooms::Generate(Params, 1 + Index, 1, Layout);
			const double Seconds = FPlatformTime::Seconds() - Start;
			InARow = bLevel ? 0 : InARow + 1;
			Result.NoLevel += InARow >= MaxAttempts ? 1 : 0;
			if (Index >= SeedCount)
			{
				continue;
			}
			Result.Seconds += Seconds;
			Result.Longest = FMath::Max(Result.Longest, Seconds);
			Result.Rejected += bLevel ? 0 : 1;
			if (bLevel)
			{
				CountArenas(Layout, Params.SmallArenaCount, Result);
			}
		}
		return Result;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMeasurementLevelPlansTest, "TypicalShooterMeasurements.LevelPlans",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMeasurementLevelPlansTest::RunTest(const FString& Parameters)
{
	using namespace MeasurementLevelPlansTest;
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	// A rejected seed is an Error of the generator when it is the only attempt.
	LOG_SCOPE_VERBOSITY_OVERRIDE(LogTypicalShooter, ELogVerbosity::Fatal);
	const int32 MaxAttempts = ULevelGenSettings::Get().MaxAttempts;
	FMeasured Total;
	int32 Seeds = 0;
	for (int32 Level = 0; Level < Run->Levels.Num(); ++Level)
	{
		for (const FRunBiomeEntry& Entry : Run->Levels[Level].Biomes)
		{
			FLevelRoomsParams Params = Run->Levels[Level].LayoutProfile->Rooms;
			LevelRoomStyles::FillPlanParams(Entry.Biome->Rooms, Params);
			const FMeasured Measured = Measure(Params, MaxAttempts);
			Total.Add(Measured);
			Seeds += SeedCount;
			AddInfo(FString::Printf(TEXT("Level %d, %s (%s): %s"), Level + 1, *Entry.Biome->GetName(),
				*Run->Levels[Level].LayoutProfile->GetName(), *Measured.ToString(SeedCount)));
		}
	}
	AddInfo(FString::Printf(TEXT("Total: %s"), *Total.ToString(FMath::Max(1, Seeds))));
	return true;
}

#endif
