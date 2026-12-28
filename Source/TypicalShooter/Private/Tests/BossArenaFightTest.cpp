// Tests for the fight of the boss arena on a built level (BossArena R5, R18): it waits for every player, seals its door, one
// boss of the level's enemy level steps out at a spawn point; won or with the waves off the door is free again.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BossArenaTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaFightTest, "TypicalShooter.BossArena.Fight.Boss", RunBuildTest::Flags)
bool FBossArenaFightTest::RunTest(const FString& Parameters)
{
	const BossArenaTest::FBossLevel Level;
	if (!TestNotNull(TEXT("The boss arena"), Level.Arena))
	{
		return false;
	}
	// Its first cell is in the middle: clear of the doorway.
	Level.SpawnPlayer(Level.Arena->Cells[0]);
	APawn* Late = Level.SpawnPlayer(Level.Builder->GetLayout().GetElevatorCell(Level.Builder->GetLayout().Entrance));
	Level.Fixture.Tick(3.f);
	TestTrue(TEXT("It waits for the other player"), Level.Arena->GetState() == ELevelArenaState::Gathering && Level.GetEnemies().IsEmpty());

	Late->SetActorLocation(Level.In(Level.Arena->Cells[0]) + FVector(50.f, 0.f, 0.f));
	Level.Fixture.Tick(3.f);
	TestTrue(TEXT("Everybody inside: the fight, its only door sealed"), Level.Arena->IsFighting() && Level.IsSealed());
	const TArray<AEnemyCharacter*> Enemies = Level.GetEnemies();
	if (!TestEqual(TEXT("One boss"), Enemies.Num(), 1))
	{
		return false;
	}
	TestEqual(TEXT("At the level of the level's enemies"), Enemies[0]->GetEnemyLevel(), 5);
	const FVector At = Enemies[0]->GetActorLocation();
	TestTrue(TEXT("At a spawn point"), Level.Arena->SpawnPoints.ContainsByPredicate([&](const FTransform& Point)
	{
		return FVector::Dist2D(Point.GetLocation(), At) < Level.Builder->GetGeometry().TileSize * 0.5f;
	}));

	Enemies[0]->Destroy();
	Level.Fixture.Tick(1.f);
	TestTrue(TEXT("The boss dead: won, the door is free"), Level.Arena->IsCleared() && !Level.IsSealed());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBossArenaFightNoWavesTest, "TypicalShooter.BossArena.Fight.NoWaves", RunBuildTest::Flags)
bool FBossArenaFightNoWavesTest::RunTest(const FString& Parameters)
{
	const BossArenaTest::FNoWavesScope NoWaves;
	const BossArenaTest::FBossLevel Level;
	if (!TestNotNull(TEXT("The boss arena"), Level.Arena))
	{
		return false;
	}
	Level.SpawnPlayer(Level.Arena->Cells[0]);
	Level.Fixture.Tick(3.f);
	TestTrue(TEXT("Won at once, without the boss"), Level.Arena->IsCleared() && !Level.IsSealed() && Level.GetEnemies().IsEmpty());
	return true;
}

#endif
