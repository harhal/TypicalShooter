// Tests for the lasers of the selected mechanism (TileStates R36-R38a): one per target, coloured by its power, in any state,
// gone with the selection; none for other objects or towards its own source.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "ShootingTestFixture.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/States/LevelPowerBeam.h"
#include "LevelGen/States/LevelPowerLinksComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "PowerGrid/PowerSourceItems.h"
#include "TileStatesTestActors.h"
#include "TypicalShooterPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesLinkBeamTest, "TypicalShooter.TileStates.LinkBeam",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTileStatesLinkBeamTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	ALevelMechanism* Mechanism = World.SpawnActor<ALevelMechanism>();
	auto SpawnObject = [&World](const FVector& At)
	{
		ATileStatesTestObject* Object = World.SpawnActor<ATileStatesTestObject>();
		USceneComponent* Root = NewObject<USceneComponent>(Object);
		Object->SetRootComponent(Root);
		Root->RegisterComponent();
		Object->SetActorLocation(At);
		return Object;
	};
	ATileStatesTestObject* Near = SpawnObject(FVector(500.f, 0.f, 0.f));
	ATileStatesTestObject* Far = SpawnObject(FVector(0.f, 900.f, 300.f));
	ATileStatesTestObject* Source = SpawnObject(FVector(-700.f, 0.f, 0.f));
	Near->State->AddSource(Mechanism->GetStates());
	Far->State->AddSource(Mechanism->GetStates());
	Mechanism->GetStates()->AddSource(Source->State);

	ULevelPowerLinksComponent* Links = NewObject<ULevelPowerLinksComponent>(World.SpawnActor<AActor>());
	Links->RegisterComponent();
	const TArray<TObjectPtr<ALevelPowerBeam>>& Beams = Links->GetBeams();
	Links->ShowLinksOf(Mechanism);
	if (!TestEqual(TEXT("A laser per target, none to its source"), Beams.Num(), 2))
	{
		return false;
	}
	TestEqual(TEXT("From the mechanism"), Beams[0]->GetStart(), Mechanism->GetStates()->GetLinkPoint());
	TestEqual(TEXT("to the first target"), Beams[0]->GetEnd(), Near->State->GetLinkPoint());
	TestEqual(TEXT("and to the second"), Beams[1]->GetEnd(), Far->State->GetLinkPoint());
	TestEqual(TEXT("Not powering (and without power itself): gold"), Beams[0]->GetColor(), EHudColor::Interactive);
	TestTrue(TEXT("The bar spans the link"), Beams[0]->GetBar()->Bounds.GetBox().ExpandBy(5.0).IsInside(Beams[0]->GetEnd()));
	TestFalse(TEXT("Only on this machine"), Beams[0]->GetIsReplicated());

	Mechanism->InventoryComponent->AddItem(PowerSourceItems::MakeSoul(), FHhAxialCoord(0, 0));
	Links->ShowLinksOf(Mechanism);
	TestEqual(TEXT("Powering: cyan at once"), Beams[1]->GetColor(), EHudColor::Player);
	Mechanism->GetStates()->SetBroken(true);
	Links->ShowLinksOf(Mechanism);
	TestEqual(TEXT("Broken: still shown"), Beams.Num(), 2);

	Far->Destroy();
	Links->ShowLinksOf(Mechanism);
	TestEqual(TEXT("A target gone: its laser too"), Beams.Num(), 1);
	const TWeakObjectPtr<ALevelPowerBeam> Last = Beams[0].Get();
	Links->ShowLinksOf(Near);
	TestTrue(TEXT("Another object selected: none"), Beams.IsEmpty() && !Last.IsValid());
	Links->ShowLinksOf(Mechanism);
	Links->ShowLinksOf(nullptr);
	TestTrue(TEXT("Nothing selected: none"), Beams.IsEmpty());

	const FProperty* Targets = FindFProperty<FProperty>(ULevelStateComponent::StaticClass(), TEXT("Targets"));
	TestTrue(TEXT("Clients know the targets"), Targets && Targets->HasAnyPropertyFlags(CPF_Net));
	TestNotNull(TEXT("The player controller shows them"), GetDefault<ATypicalShooterPlayerController>()->FindComponentByClass<ULevelPowerLinksComponent>());
	return true;
}

#endif
