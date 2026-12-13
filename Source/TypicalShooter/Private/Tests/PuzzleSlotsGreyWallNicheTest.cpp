// The grey wall niche prefab (PuzzleSlots R6, R14): a wall segment with a recess and a trigger slot facing the room.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "LevelGen/GreyBox/LevelGreyWallNiche.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsGreyWallNicheTest, "TypicalShooter.PuzzleSlots.GreyWallNiche",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPuzzleSlotsGreyWallNicheTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture;
	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	ULevelTile* Tile = NewObject<ULevelTile>();
	Tile->Role = ELevelTileRole::WallNiche;
	Tile->Prefab = ALevelGreyWallNiche::StaticClass();
	const TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckInWorld(*Fixture.World, *Tile, Geometry);
	for (const FLevelTileIssue& Issue : Issues)
	{
		AddError(Issue.Message);
	}
	TestEqual(TEXT("A valid wall niche tile"), Issues.Num(), 0);

	const ALevelGreyWallNiche* Niche = Fixture.World->SpawnActor<ALevelGreyWallNiche>();
	TArray<ULevelTriggerSlotComponent*> Slots;
	Niche->GetComponents(Slots);
	if (!TestEqual(TEXT("One trigger slot"), Slots.Num(), 1))
	{
		return false;
	}
	for (const EArenaTriggerKind Kind : {EArenaTriggerKind::Target, EArenaTriggerKind::Destructible, EArenaTriggerKind::Button})
	{
		TestTrue(TEXT("Takes every trigger kind"), Slots[0]->Accepts(Kind));
	}
	// The face transform's +X points out of the host cell: the slot faces back into it.
	TestTrue(TEXT("The slot faces the room"), Slots[0]->GetForwardVector().Equals(-FVector::XAxisVector, 0.01));
	TestTrue(TEXT("In the recess above the floor"), Slots[0]->GetRelativeLocation().Z > 50.0 && FMath::Abs(Slots[0]->GetRelativeLocation().Y) < 1.0);
	return true;
}

#endif
