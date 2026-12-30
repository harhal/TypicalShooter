// The API of puzzle triggers, mechanisms, covers, shop offers, cabs and exits for their blueprints (NoConstantsInCode R7c-R7h): commands obey the level's
// rules whatever the graph asks, events come once per change, the first ones as instant.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"
#include "InventoryComponent.h"
#include "LevelObjectTestActors.h"
#include "ShootingTestFixture.h"
#include "Items/GameItemSettings.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Shop/JunkItems.h"

namespace LevelObjectApiTest
{
	using FEvents = TArray<FString>;

	FString State(const ETileState State, const TCHAR* Suffix = TEXT(""))
	{
		return FString::Printf(TEXT("state %d%s"), static_cast<int32>(State), Suffix);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArenaPuzzlesTriggerApiTest, "TypicalShooter.ArenaPuzzles.Triggers.Api", ShootingTest::Flags)
bool FArenaPuzzlesTriggerApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelObjectTestTrigger* Trigger = Fixture.World->SpawnActor<ALevelObjectTestTrigger>();
	TestTrue(TEXT("Appears in its state at once"), Trigger->Events == FEvents({State(ETileState::Ready, TEXT("!")), TEXT("reset!")}));

	Trigger->Events.Reset();
	Trigger->GetStates()->SetFight(true);
	TestTrue(TEXT("Sealed: does not count whatever the graph asks"), !Trigger->RequestCount() && !Trigger->IsCounted());
	Trigger->GetStates()->SetFight(false);
	TestTrue(TEXT("The graph hears of its state"), Trigger->Events == FEvents({State(ETileState::Sealed), State(ETileState::Ready)}));

	Trigger->Events.Reset();
	Trigger->bIgnoresUse = true;
	IPlayerInteractive::Execute_Interact(Trigger, EInteractionType::Press);
	TestTrue(TEXT("The graph decides what using it does"), !Trigger->IsCounted() && Trigger->Events == FEvents({TEXT("used")}));
	TestTrue(TEXT("... and may count it later"), Trigger->RequestCount() && Trigger->IsCounted());
	TestTrue(TEXT("Counted: fine to ask again, no second event"), Trigger->RequestCount() && Trigger->Events == FEvents({TEXT("used"), TEXT("counted")}));
	IPlayerInteractive::Execute_Interact(Trigger, EInteractionType::Press);
	TestEqual(TEXT("A counted one is not used again"), Trigger->Events.Num(), 2);
	Trigger->ResetTrigger();
	TestTrue(TEXT("The graph hears of the reset"), Trigger->Events.Last() == TEXT("reset"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsMechanismApiTest, "TypicalShooter.LevelRooms.MechanismApi", ShootingTest::Flags)
bool FLevelRoomsMechanismApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelObjectTestMechanism* Mechanism = Fixture.World->SpawnActor<ALevelObjectTestMechanism>();
	TestTrue(TEXT("Appears in its state at once"), Mechanism->Events == FEvents({State(ETileState::Ready, TEXT("!")), TEXT("idle!")}));

	Mechanism->Events.Reset();
	Mechanism->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("The graph hears it powers"), Mechanism->IsPowering() && Mechanism->Events == FEvents({TEXT("powering")}));
	Mechanism->GetStates()->SetFight(true);
	TestTrue(TEXT("... and of its state, powering on"), Mechanism->IsPowering() && Mechanism->GetTileState() == ETileState::Sealed
		&& Mechanism->Events == FEvents({TEXT("powering"), State(ETileState::Sealed)}));

	ALevelObjectTestMechanism* Full = Fixture.World->SpawnActorDeferred<ALevelObjectTestMechanism>(ALevelObjectTestMechanism::StaticClass(), FTransform::Identity);
	Full->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	Full->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("One with its element inside appears powering"), Full->Events == FEvents({State(ETileState::Ready, TEXT("!")), TEXT("powering!")}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCoverApiTest, "TypicalShooter.LevelRooms.Cover.Api", ShootingTest::Flags)
bool FLevelRoomsCoverApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	auto Spawn = [&Fixture](const ELevelCoverKind Kind)
	{
		ALevelObjectTestCover* Cover = Fixture.World->SpawnActorDeferred<ALevelObjectTestCover>(ALevelObjectTestCover::StaticClass(), FTransform::Identity);
		Cover->SetKind(Kind);
		Cover->FinishSpawning(FTransform::Identity);
		return Cover;
	};
	auto AddMesh = [](AActor& Owner)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(&Owner);
		Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Mesh->SetupAttachment(Owner.GetRootComponent());
		Mesh->RegisterComponent();
		return Mesh;
	};
	ALevelObjectTestCover* Slab = Spawn(ELevelCoverKind::DestructibleFull);
	TestTrue(TEXT("The graph hears of its shape"), Slab->Events == FEvents({TEXT("shape")}));
	UStaticMeshComponent* Mesh = AddMesh(*Slab);
	TestTrue(TEXT("A slab has one wall"), Slab->FitWall(Mesh, 0) && !Slab->FitWall(AddMesh(*Slab), 1));
	TestTrue(TEXT("... of its size, on its floor"), Mesh->Bounds.GetBox().Equals(FBox(FVector(-20.0, -100.0, 0.0), FVector(20.0, 100.0, 100.0)), 1.0));
	TestTrue(TEXT("A corner has two walls"), Spawn(ELevelCoverKind::Corner)->FitWall(AddMesh(*Slab), 1) && !Spawn(ELevelCoverKind::Corner)->FitWall(AddMesh(*Slab), 2));
	TestTrue(TEXT("A pillar has three"), Spawn(ELevelCoverKind::Pillar)->FitWall(AddMesh(*Slab), 2));

	ALevelObjectTestCover* Plain = Spawn(ELevelCoverKind::Full);
	TestTrue(TEXT("Plain cover does not break whatever the graph asks"), !Plain->Break() && !Plain->IsBroken());
	Slab->Events.Reset();
	TestTrue(TEXT("Destructible cover does, once"), Slab->Break() && !Slab->Break() && Slab->Events == FEvents({TEXT("broken")}));
	TestTrue(TEXT("A broken one shows and blocks nothing"), !Slab->FitWall(Mesh, 0) && !Mesh->IsVisible() && !Mesh->IsCollisionEnabled());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShopOfferApiTest, "TypicalShooter.Shop.OfferApi", ShootingTest::Flags)
bool FShopOfferApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelObjectTestOffer* Offer = Fixture.World->SpawnActorDeferred<ALevelObjectTestOffer>(ALevelObjectTestOffer::StaticClass(), FTransform::Identity);
	Offer->SetOffer(GameItems::MakeSoul(), {{ItemTags::Item_Kind_Chrome, 1}});
	Offer->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("Appears waiting for its price"), Offer->Events == FEvents({State(ETileState::AwaitingPower, TEXT("!"))}));
	Offer->Events.Reset();
	Offer->InventoryComponent->AddItem(GameItems::MakeJunk(ItemTags::Item_Kind_Chrome), FHhAxialCoord(0, 0));
	TestTrue(TEXT("The graph hears it is sold, once"), Offer->IsSold() && Offer->Events == FEvents({State(ETileState::Ready), TEXT("sold")}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsCabApiTest, "TypicalShooter.LevelRooms.CabApi", ShootingTest::Flags)
bool FLevelRoomsCabApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelObjectTestCab* Cab = Fixture.World->SpawnActorDeferred<ALevelObjectTestCab>(ALevelObjectTestCab::StaticClass(), FTransform::Identity);
	TestTrue(TEXT("Without a doorway there is no gate"), !Cab->HasDoor());
	Cab->DoorFace = 2;
	Cab->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("Appears resting"), Cab->Events == FEvents({TEXT("face"), TEXT("rests!")}));
	TestTrue(TEXT("Its gate turns to the doorway"), Cab->HasDoor() && FMath::IsNearlyEqual(Cab->GetDoorRotation().Yaw, 120.0, 0.01));

	Cab->Events.Reset();
	Cab->StartRide(200.f, 0.f);
	TestTrue(TEXT("The graph hears of the ride at once"), Cab->IsRiding() && Cab->Events == FEvents({TEXT("rides")}));
	TestEqual(TEXT("A ride by its speed"), Cab->GetRideDuration(), 2.f);
	Fixture.Tick(1.f);
	TestTrue(TEXT("Half way"), Cab->GetRideOffset() > 0.f && Cab->GetRideOffset() < 200.f);
	TestTrue(TEXT("The shaft moves within one spacing"), Cab->GetShaftScroll(30.f) >= 0.f && Cab->GetShaftScroll(30.f) < 30.f);
	Fixture.Tick(1.5f);
	TestTrue(TEXT("... and of its end, once"), !Cab->IsRiding() && Cab->Events == FEvents({TEXT("rides"), TEXT("rests")}));
	TestEqual(TEXT("There"), Cab->GetRideOffset(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenExitApiTest, "TypicalShooter.LevelGen.Exit.Api", ShootingTest::Flags)
bool FLevelGenExitApiTest::RunTest(const FString& Parameters)
{
	using namespace LevelObjectApiTest;
	ShootingTest::FWorldFixture Fixture(true);
	ALevelObjectTestExit* Exit = Fixture.World->SpawnActor<ALevelObjectTestExit>();
	int32 Uses = 0;
	Exit->GetUsedDelegate().AddLambda([&Uses](const ALevelExit*) { ++Uses; });
	TestTrue(TEXT("Appears with everything told"), Exit->Events == FEvents({TEXT("destination"), State(ETileState::Ready, TEXT("!")), TEXT("leaves!")}));

	Exit->Events.Reset();
	Exit->SetNextParams(FLevelParams());
	Exit->SetWaiting(true);
	Exit->GetStates()->SetFight(true);
	TestTrue(TEXT("The graph hears of every change"), Exit->Events == FEvents({TEXT("destination"), TEXT("waits"), State(ETileState::Sealed)}));
	TestTrue(TEXT("Sealed: no way out whatever the graph asks"), !Exit->RequestUse() && Uses == 0);
	Exit->GetStates()->SetFight(false);

	Exit->Events.Reset();
	Exit->bIgnoresUse = true;
	IPlayerInteractive::Execute_Interact(Exit, EInteractionType::Enter);
	TestTrue(TEXT("The graph decides what using it does"), Uses == 0 && Exit->Events == FEvents({TEXT("used")}));
	TestTrue(TEXT("... and may lead out later"), Exit->RequestUse() && Uses == 1);
	return true;
}

#endif
