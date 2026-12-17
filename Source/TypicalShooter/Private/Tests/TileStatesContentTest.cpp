// The generated tile sets bring both kinds of power (TileStates R34): mechanisms for souls and for batteries, each with its
// own effort and weight.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTileSet.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesContentTest, "TypicalShooter.TileStates.Content",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesContentTest::RunTest(const FString& Parameters)
{
	for (TObjectPtr<const ULevelTileSet> Set : {LoadObject<ULevelTileSet>(nullptr, TEXT("/Game/LevelGen/Tiles/DA_TileSet_GreyRooms.DA_TileSet_GreyRooms")),
		LoadObject<ULevelTileSet>(nullptr, TEXT("/Game/LevelGen/Slums/Tiles/DA_TileSet_Slums.DA_TileSet_Slums"))})
	{
		if (!TestNotNull(TEXT("The set"), Set.Get()))
		{
			continue;
		}
		TMap<EPowerSourceRefill, int32> Efforts;
		for (const FLevelSlotObjectEntry& Entry : Set->SlotObjects)
		{
			const UClass* Class = Entry.Object && Entry.Weight > 0.f ? Entry.Object->Prefab.LoadSynchronous() : nullptr;
			if (Class && Class->IsChildOf<ALevelMechanism>())
			{
				const ALevelMechanism* Mechanism = Class->GetDefaultObject<ALevelMechanism>();
				Efforts.Add(Mechanism->Resource, Mechanism->GetStates()->Effort);
			}
		}
		TestEqual(Set->GetName() + TEXT(": a soul is the harder one"), Efforts.FindRef(EPowerSourceRefill::Soul), 3);
		TestEqual(Set->GetName() + TEXT(": a battery"), Efforts.FindRef(EPowerSourceRefill::Battery), 2);
	}
	return true;
}

#endif
