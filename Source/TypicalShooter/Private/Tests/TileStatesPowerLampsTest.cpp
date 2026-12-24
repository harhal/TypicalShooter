// Tests for the power lamps of level objects (TileStates R38b-R38e): a row in the object's prefab shows how far its sources
// are, a door on the side of the source; a trigger counted now fires a short laser at the lamp it lights.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InventoryComponent.h"
#include "LevelDoorTestContent.h"
#include "ShootingTestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/Puzzles/ArenaPuzzleActor.h"
#include "LevelGen/States/LevelPowerBeam.h"
#include "LevelGen/States/LevelPowerLampsComponent.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Items/GameItemSettings.h"

namespace TileStatesPowerLampsTest
{
	/** A puzzle of Count buttons standing at Location; no arena: it waits, its buttons are ready. */
	AArenaPuzzle* SpawnPuzzle(UWorld& World, const FVector& Location, const int32 Count)
	{
		AArenaPuzzle* Puzzle = World.SpawnActorDeferred<AArenaPuzzle>(AArenaPuzzle::StaticClass(), FTransform(Location));
		Puzzle->Spec.Kind = EArenaPuzzleKind::PressAllButtons;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Puzzle->Triggers.Add(TileTestContent::SpawnSlotObject<AArenaButtonTrigger>(World, ELevelSlotKind::Button, Location + FVector(300.f, 200.f * Index, 0.f)));
		}
		Puzzle->FinishSpawning(FTransform(Location));
		return Puzzle;
	}

	/** The door's power lamps on the side of +X or -X. */
	ULevelPowerLampsComponent* FindLamps(const ALevelDoor& Door, const double Side)
	{
		const TArray<ULevelPowerLampsComponent*> All = Door.GetPowerLamps();
		ULevelPowerLampsComponent* const* Found = All.FindByPredicate([Side](const ULevelPowerLampsComponent* Lamps)
		{
			return Lamps->GetRelativeLocation().X * Side > 0.0;
		});
		return Found ? *Found : nullptr;
	}

	void PressButton(AActor* Button) { IPlayerInteractive::Execute_Interact(Button, EInteractionType::Press); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesPowerLampsTest, "TypicalShooter.TileStates.PowerLamps", ShootingTest::Flags)
bool FTileStatesPowerLampsTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesPowerLampsTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	const ALevelDoor* Door = LevelDoorTest::Spawn(World, ELevelDoorState::Unlocked);
	ULevelPowerLampsComponent* Front = FindLamps(*Door, 1.0);
	ULevelPowerLampsComponent* Back = FindLamps(*Door, -1.0);
	TestEqual(TEXT("No sources: no lamps"), Front->GetVisibleLampCount() + Back->GetVisibleLampCount(), 0);
	TestTrue(TEXT("Clear of the wall"), Front->GetRelativeLocation().X > 20.0 && Back->GetRelativeLocation().X < -20.0);
	TestTrue(TEXT("Above the state lamps"), Front->GetRelativeLocation().Z > Door->GetIndicators()[0]->GetRelativeLocation().Z + 20.0);

	AArenaPuzzle* Puzzle = SpawnPuzzle(World, FVector(400.f, 0.f, 0.f), 3);
	Door->GetStates()->AddSource(Puzzle->GetStates());
	TestEqual(TEXT("A lamp per trigger on the puzzle's side"), Front->GetVisibleLampCount(), 3);
	TestEqual(TEXT("None on the other"), Back->GetVisibleLampCount(), 0);
	if (!Front->GetLamps().IsEmpty())
	{
		TestEqual(TEXT("Of the row's size"), Front->GetLamps()[0]->GetRelativeScale3D(), Front->LampScale);
	}

	ALevelMechanism* Mechanism = TileTestContent::SpawnSlotObject<ALevelMechanism>(World, ELevelSlotKind::Mechanism, FVector(-400.0, 0.0, 0.0));
	Door->GetStates()->AddSource(Mechanism->GetStates());
	TestEqual(TEXT("A lamp for the mechanism on its side"), Back->GetVisibleLampCount(), 1);
	TestFalse(TEXT("Dark while empty"), Back->IsLampLit(0));
	Mechanism->InventoryComponent->AddItem(GameItems::MakeSoul(), FHhAxialCoord(0, 0));
	TestTrue(TEXT("Lit once it powers"), Back->IsLampLit(0));
	TestNull(TEXT("A mechanism fires no laser"), Back->GetBeam());

	TestEqual(TEXT("A mechanism without sources has no power lamps"), LevelObjectLamps::GetPowerRows(*Mechanism)[0]->GetVisibleLampCount(), 0);
	Mechanism->GetStates()->AddSource(Puzzle->GetStates());
	TestEqual(TEXT("A mechanism shows its puzzle itself"), LevelObjectLamps::GetPowerRows(*Mechanism)[0]->GetVisibleLampCount(), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTileStatesTriggerBeamTest, "TypicalShooter.TileStates.TriggerBeam", ShootingTest::Flags)
bool FTileStatesTriggerBeamTest::RunTest(const FString& Parameters)
{
	using namespace TileStatesPowerLampsTest;
	ShootingTest::FWorldFixture Fixture(true);
	UWorld& World = *Fixture.World;
	const ALevelDoor* Door = LevelDoorTest::Spawn(World, ELevelDoorState::Unlocked);
	ULevelPowerLampsComponent* Front = FindLamps(*Door, 1.0);
	AArenaPuzzle* Puzzle = SpawnPuzzle(World, FVector(400.f, 0.f, 0.f), 3);
	PressButton(Puzzle->Triggers[0]);
	Door->GetStates()->AddSource(Puzzle->GetStates());
	TestNull(TEXT("Counted before the lamps knew it: no laser"), Front->GetBeam());

	PressButton(Puzzle->Triggers[2]);
	const ALevelPowerBeam* Beam = Front->GetBeam();
	if (!TestNotNull(TEXT("A counted trigger fires its laser"), Beam) || !TestEqual(TEXT("Three lamps"), Front->GetVisibleLampCount(), 3))
	{
		return false;
	}
	TestTrue(TEXT("From the trigger's body"), Beam->GetStart().Equals(Puzzle->Triggers[2]->GetStates()->GetLinkPoint())
		&& Beam->GetStart().Z > Puzzle->Triggers[2]->GetActorLocation().Z);
	TestTrue(TEXT("To the lamp it lights: the second"), Beam->GetEnd().Equals(Front->GetLamps()[1]->GetComponentLocation()));
	TestEqual(TEXT("Cyan"), Beam->GetColor(), EHudColor::Player);

	Fixture.Tick(Front->BeamTime + 0.2f);
	TestNull(TEXT("Gone after its time"), Front->GetBeam());
	Puzzle->Triggers[2]->ResetTrigger();
	TestNull(TEXT("A reset trigger fires none"), Front->GetBeam());
	return true;
}

#endif
