// Content test for the full run (RunBiomes R5): DA_Run_Default is the catalogue's run and Lvl_Rooms plays it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Run/BiomeContent.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"

namespace RunBiomeMainRunTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using namespace RunBiomeCatalogue;

	const TCHAR* RunPath = TEXT("/Game/LevelGen/Run/DA_Run_Default.DA_Run_Default");
	const TCHAR* MapPath = TEXT("/Game/LevelGen/Lvl_Rooms");

	FString GetBiomePackage(const ULevelBiome* Biome)
	{
		return Biome ? Biome->GetPackage()->GetName() : FString();
	}

	void CheckLevel(FAutomationTestBase& Test, const int32 Index, const FRunLevel& Actual, const FRunLevel& Expected)
	{
		const FString What = FString::Printf(TEXT("level %d"), Index + 1);
		Test.TestEqual(What + TEXT(": level"), Actual.Level, Expected.Level);
		Test.TestNotNull(What + TEXT(": layout profile"), Actual.LayoutProfile.Get());
		if (!Test.TestEqual(What + TEXT(": biome count"), Actual.Biomes.Num(), Expected.Biomes.Num()))
		{
			return;
		}
		for (int32 Biome = 0; Biome < Expected.Biomes.Num(); ++Biome)
		{
			Test.TestEqual(What + TEXT(": biome"), GetBiomePackage(Actual.Biomes[Biome].Biome), GetBiomePackage(Expected.Biomes[Biome].Biome));
			Test.TestEqual(What + TEXT(": weight"), Actual.Biomes[Biome].Weight, Expected.Biomes[Biome].Weight);
		}
	}

	/** The catalogue's levels over the biome assets of /Game/Biomes. */
	TArray<FRunLevel> MakeExpectedLevels(const ULevelLayoutProfile* Profile)
	{
		return MakeLevels([](const FBiome& Biome)
		{
			const FString Path = BiomeContent::GetBiomePath(Biome);
			return LoadObject<ULevelBiome>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
		}, Profile);
	}

	const URunDefinition* FindMapRun()
	{
		UPackage* Package = LoadPackage(nullptr, MapPath, LOAD_None);
		const UWorld* World = Package ? UWorld::FindWorldInPackage(Package) : nullptr;
		for (const AActor* Actor : World ? World->PersistentLevel->Actors : TArray<TObjectPtr<AActor>>())
		{
			if (const ALevelRoomsBuilder* Builder = Cast<ALevelRoomsBuilder>(Actor))
			{
				return Builder->Run;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunBiomeMainRunTest, "TypicalShooter.RunBiomes.MainRun", RunBiomeMainRunTest::Flags)
bool FRunBiomeMainRunTest::RunTest(const FString& Parameters)
{
	using namespace RunBiomeMainRunTest;
	const URunDefinition* Run = LoadObject<URunDefinition>(nullptr, RunPath);
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return true;
	}
	TestEqual(TEXT("valid run"), RunLevels::Validate(*Run).Num(), 0);
	const TArray<FRunLevel> Expected = MakeExpectedLevels(Run->Levels.IsEmpty() ? nullptr : Run->Levels[0].LayoutProfile.Get());
	if (TestEqual(TEXT("levels"), Run->Levels.Num(), Expected.Num()))
	{
		for (int32 Index = 0; Index < Expected.Num(); ++Index)
		{
			CheckLevel(*this, Index, Run->Levels[Index], Expected[Index]);
		}
	}
	TestTrue(TEXT("Lvl_Rooms plays DA_Run_Default"), FindMapRun() == Run);
	return true;
}

#endif
