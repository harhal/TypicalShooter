// The map's player start follows the built level's entrance, where players who join later appear.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelBiomeTestFixture.h"
#include "LevelCoresTestFixture.h"
#include "RunBuildTestFixture.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerStart.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelRoomsEntranceStartTest, "TypicalShooter.LevelRooms.PlayerStartMovesToEntrance",
	RunBuildTest::Flags)
bool FLevelRoomsEntranceStartTest::RunTest(const FString& Parameters)
{
	using namespace RunBuildTest;
	ShootingTest::FWorldFixture Fixture(true);
	const APlayerStart* Start = Fixture.World->SpawnActor<APlayerStart>(FVector(-9000.0, -9000.0, 0.0), FRotator::ZeroRotator);
	ALevelRoomsBuilder* Builder = LevelParamsTest::SpawnBuilder(*Fixture.World);
	Builder->Biome = MakeBiome();
	Builder->Seed = 7;
	Builder->FinishSpawning(FTransform::Identity);

	const FVector Expected = Builder->GetEntranceLocation()
		+ FVector(0.0, 0.0, Start->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	TestTrue(TEXT("The player start stands at the entrance"), Start->GetActorLocation().Equals(Expected, 1.0));
	return true;
}

#endif
