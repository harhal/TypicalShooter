// The run's tile sets bring both kinds of power (TileStates R34): mechanisms for souls and for batteries, each with an
// effort; where a set has both, the soul one is the harder. Checked on the run's content as authored (RunContentTest).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "RunContentTestFixture.h"

namespace TileStatesContentTest
{
	/** Effort of the set's (weighted) mechanisms per resource; the harder one if a resource has several. */
	TMap<EPowerResourceKind, int32> GetMechanismEfforts(const ULevelTileSet& Set)
	{
		TMap<EPowerResourceKind, int32> Efforts;
		for (const FLevelSlotObjectEntry& Entry : Set.SlotObjects)
		{
			const UClass* Class = Entry.Object && Entry.Weight > 0.f ? Entry.Object->Prefab.LoadSynchronous() : nullptr;
			if (Class && Class->IsChildOf<ALevelMechanism>())
			{
				const ALevelMechanism* Mechanism = Class->GetDefaultObject<ALevelMechanism>();
				int32& Effort = Efforts.FindOrAdd(Mechanism->Resource, 0);
				Effort = FMath::Max(Effort, Mechanism->GetStates()->Effort);
			}
		}
		return Efforts;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesContentTest, "TypicalShooter.TileStates.Content",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesContentTest::RunTest(const FString& Parameters)
{
	const URunDefinition* Run = RunContentTest::LoadRun();
	if (!TestNotNull(TEXT("DA_Run_Default"), Run))
	{
		return false;
	}
	TSet<const ULevelTileSet*> Sets;
	for (const ULevelBiome* Biome : RunContentTest::GetBiomes(*Run))
	{
		for (const ULevelRoomStyle* Style : RunContentTest::GetStyles(*Biome))
		{
			if (Style->TileSet)
			{
				Sets.Add(Style->TileSet);
			}
		}
	}
	TSet<EPowerResourceKind> Kinds;
	for (const ULevelTileSet* Set : Sets)
	{
		const TMap<EPowerResourceKind, int32> Efforts = TileStatesContentTest::GetMechanismEfforts(*Set);
		for (const TPair<EPowerResourceKind, int32>& Each : Efforts)
		{
			Kinds.Add(Each.Key);
			TestTrue(Set->GetName() + TEXT(": a mechanism takes a battery or a soul"),
				Each.Key == EPowerResourceKind::Battery || Each.Key == EPowerResourceKind::Soul);
			TestTrue(Set->GetName() + TEXT(": a mechanism takes effort"), Each.Value > 0);
		}
		if (Efforts.Contains(EPowerResourceKind::Soul) && Efforts.Contains(EPowerResourceKind::Battery))
		{
			TestTrue(Set->GetName() + TEXT(": a soul is the harder one"), Efforts[EPowerResourceKind::Soul] > Efforts[EPowerResourceKind::Battery]);
		}
	}
	TestTrue(TEXT("The run has mechanisms for souls"), Kinds.Contains(EPowerResourceKind::Soul));
	TestTrue(TEXT("The run has mechanisms for batteries"), Kinds.Contains(EPowerResourceKind::Battery));
	return true;
}

#endif
