// The door prefabs of the run's styles (NoConstantsInCode R1-R3, R7b): put together in the blueprint, whose graph opens a
// ready door for who comes near, shows it shut, open and broken, and leaves the level's rules alone.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelDoorTestContent.h"
#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "GameFramework/DefaultPawn.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"

namespace LevelTilesDoorContentTest
{
	/** Two of them, one on each side of the doorway. */
	template <typename T>
	bool AreOnBothSides(const TArray<T*>& Parts)
	{
		return Parts.Num() == 2 && Parts[0]->GetRelativeLocation().X * Parts[1]->GetRelativeLocation().X < 0.0;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesDoorContentTest, "TypicalShooter.LevelTiles.DoorContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesDoorContentTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesDoorContentTest;
	TArray<UClass*> Prefabs = RunContentTest::GetPrefabs(ELevelTileRole::Door);
	TestTrue(TEXT("The run's styles have doors"), Prefabs.Num() > 1);
	Prefabs.AddUnique(TileTestContent::GetPrefab(ELevelTileRole::Door));
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	const FVector Far(0.0, 5000.0, 90.0);
	APawn* Pawn = World.SpawnActor<ADefaultPawn>(Far, FRotator::ZeroRotator);
	for (UClass* Prefab : Prefabs)
	{
		const FString Name = Prefab->GetName();
		if (!TestTrue(Name + TEXT(" is put together in the blueprint"), TileTestContent::IsPutTogetherInBlueprint(World, Prefab)))
		{
			continue;
		}
		ALevelDoor* Door = LevelDoorTest::Spawn(World, ELevelDoorState::Arena, FTransform::Identity, Prefab);
		TInlineComponentArray<ULevelSlotComponent*> Slots(Door);
		TestTrue(Name + TEXT(": state and power lamps on both sides"), AreOnBothSides(Door->GetIndicators()) && AreOnBothSides(Door->GetPowerLamps()));
		TestTrue(Name + TEXT(": a mechanism fits on both sides"), AreOnBothSides(TArray<ULevelSlotComponent*>(Slots)));
		TestTrue(Name + TEXT(": a destructible wall has its durability"), Door->DestructibleDurability > 0.f);
		TestTrue(Name + TEXT(": shut, it blocks"), !Door->IsOpen() && LevelDoorTest::Blocks(*Door));

		Pawn->SetActorLocation(FVector(150.0, 0.0, 90.0));
		Fixture.Tick(0.5f);
		TestTrue(Name + TEXT(": opens for who comes near"), Door->IsOpen() && !LevelDoorTest::Blocks(*Door));
		Pawn->SetActorLocation(FVector(0.0, 0.0, 90.0));
		TestTrue(Name + TEXT(": knows who stands in the doorway"), Door->IsDoorwayTaken());
		Pawn->SetActorLocation(Far);
		Fixture.Tick(0.5f);
		TestTrue(Name + TEXT(": shuts behind them"), !Door->IsOpen() && LevelDoorTest::Blocks(*Door));
		Door->GetStates()->SetBroken(true);
		TestTrue(Name + TEXT(": broken, it blocks"), LevelDoorTest::Blocks(*Door));
		Door->Destroy();

		Door = LevelDoorTest::Spawn(World, ELevelDoorState::Open, FTransform::Identity, Prefab);
		TestTrue(Name + TEXT(": an open doorway is open at once"), Door->IsOpen() && !LevelDoorTest::Blocks(*Door));
		Door->Destroy();
	}
	return true;
}

#endif
