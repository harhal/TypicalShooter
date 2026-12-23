// Tests for ALevelMechanism in a bare world: powers while it holds its resource (LevelRooms R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Items/GameItemSettings.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsMechanismTest, "TypicalShooter.LevelRooms.Mechanism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelRoomsMechanismTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	ALevelMechanism* Mechanism = TileTestContent::SpawnSlotObject<ALevelMechanism>(*Fixture.World, ELevelSlotKind::Mechanism, FVector(100.0, 0.0, 0.0));
	TestTrue(TEXT("Stands where spawned"), Mechanism->GetActorLocation().Equals(FVector(100.f, 0.f, 0.f), 1.f));
	TestEqual(TEXT("A small container"), Mechanism->InventoryComponent->GetGridRadius(), 1);
	TestFalse(TEXT("Empty: gives no power"), Mechanism->IsPowering());
	int32 Changes = 0;
	Mechanism->GetStates()->GetPoweringChangedDelegate().AddLambda([&Changes](ULevelStateComponent*) { ++Changes; });

	Mechanism->InventoryComponent->AddItem(GameItems::MakeBattery(), FHhAxialCoord(0, 0));
	TestFalse(TEXT("A battery does not feed a soul mechanism"), Mechanism->IsPowering());
	Mechanism->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(1, 0));
	TestTrue(TEXT("A soul makes it power"), Mechanism->IsPowering());
	TestEqual(TEXT("Change broadcast once"), Changes, 1);
	TestTrue(TEXT("Name says it powers"), IPlayerInteractive::Execute_GetInteractionName(Mechanism).ToString().Contains(TEXT("powering")));

	UInventoryItem* Soul = nullptr;
	for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Mechanism->InventoryComponent->GetPlacedItems())
	{
		Soul = Placed.Value == FHhAxialCoord(1, 0) ? Placed.Key : Soul;
	}
	Mechanism->InventoryComponent->RemoveItem(Soul);
	TestFalse(TEXT("Taking the soul stops it"), Mechanism->IsPowering());
	TestTrue(TEXT("Name says what it needs"), IPlayerInteractive::Execute_GetInteractionName(Mechanism).ToString().Contains(TEXT("soul")));

	ALevelMechanism* BatteryMechanism = Fixture.World->SpawnActorDeferred<ALevelMechanism>(TileTestContent::GetSlotPrefab(ELevelSlotKind::Mechanism), FTransform::Identity);
	BatteryMechanism->Resource = EPowerSourceRefill::Battery;
	BatteryMechanism->FinishSpawning(FTransform::Identity);
	BatteryMechanism->InventoryComponent->AddItem(GameItems::MakeBattery(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("A charged battery feeds a battery mechanism"), BatteryMechanism->IsPowering());
	return true;
}

#endif
