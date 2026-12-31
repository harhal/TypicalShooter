// PIE sessions of the automation tests start with an empty progress in a save slot of their own: what the player opened or
// went through on this machine neither changes a test nor is changed by it. A test that prepares a save itself
// (StoryTest::UseSave) keeps it.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Editor.h"
#include "Kismet/GameplayStatics.h"
#include "Meta/MetaProgressSettings.h"

namespace MetaProgressTestSave
{
	const TCHAR* Suffix = TEXT("_AutomationTest");
	const TCHAR* Slot = TEXT("Pie_AutomationTest");

	struct FGuard
	{
		FGuard()
		{
			FEditorDelegates::PreBeginPIE.AddRaw(this, &FGuard::Begin);
			FEditorDelegates::EndPIE.AddRaw(this, &FGuard::End);
		}

		void Begin(bool)
		{
			FString& SlotName = GetMutableDefault<UMetaProgressSettings>()->SlotName;
			if (GIsAutomationTesting && !SlotName.EndsWith(Suffix))
			{
				PlayerSlot = SlotName;
				SlotName = Slot;
				UGameplayStatics::DeleteGameInSlot(Slot, 0);
			}
		}

		void End(bool)
		{
			if (PlayerSlot)
			{
				GetMutableDefault<UMetaProgressSettings>()->SlotName = *PlayerSlot;
				PlayerSlot.Reset();
				UGameplayStatics::DeleteGameInSlot(Slot, 0);
			}
		}

		TOptional<FString> PlayerSlot;
	};

	FGuard Guard;
}

#endif
