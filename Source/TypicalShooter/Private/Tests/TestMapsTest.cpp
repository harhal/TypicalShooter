// The PIE tests' own map (Docs/Testing.md): Lvl_TestSandbox holds what the sandbox flow tests rely on, so a change to it
// shows here first instead of as a puzzling flow test failure.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Level.h"
#include "Engine/World.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "ItemsContainer.h"
#include "Shooting/TargetDummy.h"
#include "Tests/TestMaps.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTestMapsSandboxContentTest, "TypicalShooter.Tests.SandboxMapContent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FTestMapsSandboxContentTest::RunTest(const FString& Parameters)
{
	const UWorld* Map = LoadObject<UWorld>(nullptr, *TestMaps::ObjectPath(TestMaps::Sandbox));
	if (!TestNotNull(TEXT("Lvl_TestSandbox exists"), Map))
	{
		return false;
	}
	int32 Containers = 0;
	int32 Dummies = 0;
	int32 Spawners = 0;
	for (const AActor* Actor : Map->PersistentLevel->Actors)
	{
		Containers += Cast<AItemsContainer>(Actor) != nullptr;
		Dummies += Cast<ATargetDummy>(Actor) != nullptr;
		Spawners += Cast<AEnemyWaveSpawner>(Actor) != nullptr;
	}
	TestTrue(TEXT("Two item containers (inventory / power grid flows)"), Containers >= 2);
	TestTrue(TEXT("Target dummies (shooting flows)"), Dummies >= 1);
	TestTrue(TEXT("An enemy wave spawner (enemy flows)"), Spawners >= 1);
	return true;
}

#endif
