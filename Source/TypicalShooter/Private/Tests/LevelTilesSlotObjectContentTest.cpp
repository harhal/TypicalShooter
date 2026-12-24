// The puzzle triggers and mechanisms of the run's styles (NoConstantsInCode R1-R3, R7c, R7d): put together in the blueprint,
// whose graph shows an idle, a counted and a powering one differently and brings the idle look back.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleTrigger.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Misc/DataValidation.h"

namespace LevelTilesSlotObjectContentTest
{
	/** What a player tells its state by: seen or not, and in what material (an instance made at runtime: by its parent). */
	FString GetLook(const AActor& Object)
	{
		const UStaticMeshComponent* Body = TileTestContent::GetBody(Object);
		const UMaterialInterface* Material = Body->GetMaterial(0);
		const UMaterialInstanceDynamic* Themed = Cast<UMaterialInstanceDynamic>(Material);
		return Body->IsVisible() ? GetPathNameSafe(Themed ? Themed->Parent.Get() : Material) : TEXT("hidden");
	}

	bool StandsOnFloor(const AActor& Object)
	{
		return FMath::IsNearlyEqual(TileTestContent::GetBody(Object)->Bounds.GetBox().Min.Z, Object.GetActorLocation().Z, 1.0);
	}

	/** Lasers of its links start and end inside its body. */
	bool IsLinkedAtBody(const AActor& Object, const ULevelStateComponent& States)
	{
		return TileTestContent::GetBody(Object)->Bounds.GetBox().ExpandBy(1.0).IsInside(States.GetLinkPoint());
	}

	bool IsValidPrefab(UClass* Prefab)
	{
		FDataValidationContext Context;
		return Prefab->GetDefaultObject()->IsDataValid(Context) != EDataValidationResult::Invalid;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesTriggerContentTest, "TypicalShooter.LevelTiles.TriggerContent", ShootingTest::Flags)
bool FLevelTilesTriggerContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesSlotObjectContentTest;
	ShootingTest::FWorldFixture Fixture(true);
	for (const ELevelSlotKind Kind : {ELevelSlotKind::Target, ELevelSlotKind::Destructible, ELevelSlotKind::Button})
	{
		const TArray<UClass*> Prefabs = RunContentTest::GetSlotPrefabs(Kind);
		TestTrue(LevelSlotObjects::GetKindName(Kind) + TEXT(": the run's styles have them"), Prefabs.Num() > 1);
		for (UClass* Prefab : Prefabs)
		{
			const FString Name = Prefab->GetName();
			if (!TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab)))
			{
				continue;
			}
			AArenaPuzzleTrigger* Trigger = Fixture.World->SpawnActor<AArenaPuzzleTrigger>(Prefab);
			TestTrue(Name + TEXT(" is valid"), IsValidPrefab(Prefab));
			TestTrue(Name + TEXT(" stands on the floor"), StandsOnFloor(*Trigger));
			TestTrue(Name + TEXT(": lasers go to its body"), IsLinkedAtBody(*Trigger, *Trigger->GetStates()));
			TestTrue(Name + TEXT(" takes effort"), Trigger->GetStates()->Effort > 0);
			const FString Idle = GetLook(*Trigger);
			Trigger->OnUsed();
			TestTrue(Name + TEXT(": used, it counts and looks so"), Trigger->IsCounted() && GetLook(*Trigger) != Idle);
			Trigger->ResetTrigger();
			TestEqual(Name + TEXT(": reset, it looks idle again"), GetLook(*Trigger), Idle);
			Trigger->Destroy();
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesMechanismContentTest, "TypicalShooter.LevelTiles.MechanismContent", ShootingTest::Flags)
bool FLevelTilesMechanismContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesSlotObjectContentTest;
	ShootingTest::FWorldFixture Fixture(true);
	const TArray<UClass*> Prefabs = RunContentTest::GetSlotPrefabs(ELevelSlotKind::Mechanism);
	TestTrue(TEXT("The run's styles have mechanisms"), Prefabs.Num() > 1);
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		if (!TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(*Fixture.World, Prefab)))
		{
			continue;
		}
		ALevelMechanism* Mechanism = Fixture.World->SpawnActor<ALevelMechanism>(Prefab);
		TestTrue(Name + TEXT(" is valid"), IsValidPrefab(Prefab));
		TestTrue(Name + TEXT(" stands on the floor"), StandsOnFloor(*Mechanism));
		TestTrue(Name + TEXT(": lasers go to its body"), IsLinkedAtBody(*Mechanism, *Mechanism->GetStates()));
		TestTrue(Name + TEXT(": lamps of its state and of its sources"), !LevelObjectLamps::GetStateRows(*Mechanism).IsEmpty() && !LevelObjectLamps::GetPowerRows(*Mechanism).IsEmpty());
		TestTrue(Name + TEXT(": its element fits"), Mechanism->GetPlacedItems().IsEmpty() && Mechanism->InventoryComponent->FindFreeLocation().IsSet());
		const FString Idle = GetLook(*Mechanism);
		const FString Needs = IPlayerInteractive::Execute_GetInteractionName(Mechanism).ToString();
		Mechanism->InsertElement();
		TestTrue(Name + TEXT(": with its element it powers and looks so"), Mechanism->IsPowering() && GetLook(*Mechanism) != Idle);
		TestNotEqual(Name + TEXT(": its name says so too"), IPlayerInteractive::Execute_GetInteractionName(Mechanism).ToString(), Needs);
		Mechanism->Destroy();
	}
	return true;
}

#endif
