// Tests for a mechanism that cannot be used (TileStates R9a, R9b): without its own power, sealed or broken its element can
// be neither put in nor taken out, swaps and Take All included, and the element inside keeps powering.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemsContainer.h"
#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Items/GameItemSettings.h"
#include "TileStatesTestActors.h"

namespace TileStatesUnpoweredMechanismTest
{
	const FHhAxialCoord Cell(0, 0);
	const FHhAxialCoord Free(1, 0);

	/** Nothing goes in, out, around or is swapped. */
	void CheckLocked(FAutomationTestBase& Test, const FString& When, ALevelMechanism& Mechanism, UInventoryComponent& Bag)
	{
		UInventoryComponent& Inside = *Mechanism.InventoryComponent;
		UInventoryItem* Element = Inside.GetItemAt(Cell);
		UInventoryItem* Mine = Bag.GetItemAt(Cell);
		Test.TestFalse(When + TEXT(": not taken out"), Inside.TransferItem(Element, &Bag, Free));
		Test.TestFalse(When + TEXT(": not with Take All"), Inside.TransferItemToFreeLocation(Element, &Bag));
		Test.TestFalse(When + TEXT(": not put in"), Bag.TransferItem(Mine, &Inside, Free));
		Test.TestFalse(When + TEXT(": not swapped"), Bag.TransferItem(Mine, &Inside, Cell));
		Test.TestTrue(When + TEXT(": both stay"), Inside.GetItemAt(Cell) == Element && Bag.GetItemAt(Cell) == Mine && Bag.GetNumItems() == 1);
		Test.TestTrue(When + TEXT(": keeps powering"), Mechanism.IsPowering());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesUnpoweredMechanismTest, "TypicalShooter.TileStates.UnpoweredMechanism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesUnpoweredMechanismTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesUnpoweredMechanismTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelMechanism* Mechanism = World.SpawnActor<ALevelMechanism>();
	UInventoryComponent& Inside = *Mechanism->InventoryComponent;
	UInventoryComponent& Bag = *World.SpawnActor<AItemsContainer>()->InventoryComponent;
	Bag.SetGridRadius(2);
	ULevelStateComponent* Source = World.SpawnActor<ATileStatesTestObject>()->State;
	ULevelStateComponent* States = Mechanism->GetStates();
	auto NameHas = [Mechanism](const TCHAR* Word) { return IPlayerInteractive::Execute_GetInteractionName(Mechanism).ToString().Contains(Word); };
	Inside.AddItem(GameItems::MakeSoul(), Cell);
	Bag.AddItem(GameItems::MakeSoul(), Cell);

	TestTrue(TEXT("Linked to a source without power"), States->AddSource(Source));
	CheckLocked(*this, TEXT("No power"), *Mechanism, Bag);
	TestTrue(TEXT("Its name says so"), NameHas(TEXT("no power")));
	Source->SetPowering(true);
	States->SetFight(true);
	CheckLocked(*this, TEXT("Sealed"), *Mechanism, Bag);
	TestTrue(TEXT("Its name says it is sealed"), NameHas(TEXT("sealed")));
	States->SetFight(false);

	TestTrue(TEXT("Powered: the element comes out"), Inside.TransferItem(Inside.GetItemAt(Cell), &Bag, Free));
	TestFalse(TEXT("and it gives no power"), Mechanism->IsPowering());
	TestTrue(TEXT("and goes back in"), Bag.TransferItem(Bag.GetItemAt(Free), &Inside, Cell));
	States->SetBroken(true);
	CheckLocked(*this, TEXT("Broken"), *Mechanism, Bag);
	TestTrue(TEXT("Its name says it is broken"), NameHas(TEXT("broken")));

	TestFalse(TEXT("It cannot need the power it gives (R9c)"), Source->AddSource(States));

	// A mechanism spawned with its source linked before BeginPlay is locked from the start.
	ALevelMechanism* Late = World.SpawnActorDeferred<ALevelMechanism>(ALevelMechanism::StaticClass(), FTransform::Identity);
	Late->GetStates()->SetNeedsPower(true);
	Late->FinishSpawning(FTransform::Identity);
	TestFalse(TEXT("Locked from the start"), Bag.TransferItem(Bag.GetItemAt(Cell), Late->InventoryComponent, Cell));
	return true;
}

#endif
