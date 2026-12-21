// Content test for the full run (RunBiomes R5): DA_Run_Default is the catalogue's run and Lvl_Rooms plays it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "Enemies/EnemyCharacter.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelLayoutProfile.h"
#include "Shooting/HealthComponent.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Run/BiomeContent.h"
#include "Run/RunDefinition.h"
#include "Run/RunLevels.h"

namespace RunBiomeMainRunTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using namespace RunBiomeCatalogue;

	const TCHAR* RunPath = TEXT("/Game/Levels/Runs/Common/Common/Common/DA_Run_Default.DA_Run_Default");
	const TCHAR* MapPath = TEXT("/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms");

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

	/** The catalogue's levels over the biome assets (BiomeContent::GetBiomePath). */
	TArray<FRunLevel> MakeExpectedLevels(const ULevelLayoutProfile* Profile)
	{
		return MakeLevels([](const FBiome& Biome)
		{
			const FString Path = BiomeContent::GetBiomePath(Biome);
			return LoadObject<ULevelBiome>(nullptr, *(Path + TEXT(".") + FPackageName::GetShortName(Path)));
		}, Profile);
	}

	/** The finale (RunBiomes R10): Boardroom after the last level, a finale layout, a boss stronger than BP_Boss. */
	void CheckFinale(FAutomationTestBase& Test, const URunDefinition& Run)
	{
		const FRunLevel& Finale = Run.Finale;
		const ULevelBiome* Boardroom = Finale.Biomes.Num() == 1 ? Finale.Biomes[0].Biome.Get() : nullptr;
		Test.TestEqual(TEXT("finale: the Boardroom biome"), GetBiomePackage(Boardroom), BiomeContent::GetBiomePath(GetFinale()));
		Test.TestTrue(TEXT("finale: after the last level"), !Run.Levels.IsEmpty() && Finale.Level > Run.Levels.Last().Level);
		Test.TestTrue(TEXT("finale: a finale layout"), Finale.LayoutProfile && Finale.LayoutProfile->Rooms.bFinale);
		const ULevelElevatorStyle* Lift = Boardroom ? Boardroom->Rooms.ElevatorStyle.Get() : nullptr;
		const UClass* Boss = Lift ? Lift->BossClass.LoadSynchronous() : nullptr;
		const UClass* Stub = LoadClass<AEnemyCharacter>(nullptr, TEXT("/Game/Enemies/Blueprints/Common/Test/Common/BP_Boss.BP_Boss_C"));
		if (!Test.TestTrue(TEXT("finale: its boss derives BP_Boss"), Boss && Stub && Boss != Stub && Boss->IsChildOf(Stub)))
		{
			return;
		}
		const UHealthComponent* Health = Boss->GetDefaultObject<AActor>()->FindComponentByClass<UHealthComponent>();
		const UHealthComponent* StubHealth = Stub->GetDefaultObject<AActor>()->FindComponentByClass<UHealthComponent>();
		Test.TestTrue(TEXT("finale: its boss is stronger"), Health && StubHealth && Health->MaxHealth > StubHealth->MaxHealth);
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
	CheckFinale(*this, *Run);
	TestTrue(TEXT("Lvl_Rooms plays DA_Run_Default"), FindMapRun() == Run);
	return true;
}

#endif
