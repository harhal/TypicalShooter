// What a pawn stands on in a level is spawned by each machine for itself. A movable component would be a moving base: the
// client sends it to the server, which cannot resolve it and cannot correct the client's position.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "RunContentTestFixture.h"
#include "ShootingTestFixture.h"
#include "Components/PrimitiveComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesStandableAreStillTest, "TypicalShooter.LevelTiles.StandableIsNoMovingBase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesStandableAreStillTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture(true);
	for (const ELevelTileRole Role : {ELevelTileRole::Floor, ELevelTileRole::Elevator, ELevelTileRole::Core})
	{
		for (UClass* Prefab : RunContentTest::GetPrefabs(Role))
		{
			AActor* Tile = Fixture.World->SpawnActor<AActor>(Prefab, FTransform::Identity);
			if (!TestNotNull(Prefab->GetName() + TEXT(" spawns"), Tile))
			{
				continue;
			}
			TInlineComponentArray<UPrimitiveComponent*> Parts(Tile);
			for (const UPrimitiveComponent* Part : Parts)
			{
				if (Part->IsCollisionEnabled() && Part->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
				{
					TestTrue(FString::Printf(TEXT("%s.%s is not movable"), *Prefab->GetName(), *Part->GetName()),
						Part->Mobility != EComponentMobility::Movable);
				}
			}
			// A still part under a movable one does not attach: it is left where the actor spawned.
			for (const USceneComponent* Part : TInlineComponentArray<USceneComponent*>(Tile))
			{
				TestTrue(FString::Printf(TEXT("%s.%s is attached"), *Prefab->GetName(), *Part->GetName()),
					Part == Tile->GetRootComponent() || Part->GetAttachParent() != nullptr);
			}
			Tile->Destroy();
		}
	}
	return true;
}

#endif
