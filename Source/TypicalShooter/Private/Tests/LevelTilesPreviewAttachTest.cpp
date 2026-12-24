// The tile preview holds its prefab. Floors and cores are still: showing one, and showing it again, must not be refused
// by the engine (a still part under a movable parent does not attach, a still component does not move in a game world).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ShootingTestFixture.h"
#include "TileTestContent.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTilePreview.h"
#include "Misc/OutputDeviceRedirector.h"

namespace LevelTilesPreviewAttachTest
{
	struct FRefusals : FOutputDevice
	{
		int32 Num = 0;

		virtual void Serialize(const TCHAR* Message, const ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			const FStringView Text(Message);
			Num += Text.Contains(TEXT("is not static")) || Text.Contains(TEXT("has to be 'Movable'")) ? 1 : 0;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesPreviewAttachTest, "TypicalShooter.LevelTiles.PreviewHoldsStillPrefab",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesPreviewAttachTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture Fixture;
	ULevelTile* Tile = NewObject<ULevelTile>();
	Tile->Role = ELevelTileRole::Floor;
	Tile->Prefab = TileTestContent::GetPrefab(ELevelTileRole::Floor);
	LevelTilesPreviewAttachTest::FRefusals Refusals;
	GLog->AddOutputDevice(&Refusals);
	ALevelTilePreview* Preview = Fixture.World->SpawnActor<ALevelTilePreview>();
	Preview->Tile = Tile;
	Preview->Rebuild();
	Preview->Rebuild();
	GLog->FlushThreadedLogs();
	GLog->RemoveOutputDevice(&Refusals);

	const AActor* Shown = Preview->GetPrefabActor();
	TestTrue(TEXT("The prefab hangs on the preview"),
		Shown && Shown->GetRootComponent()->GetAttachParent() != nullptr);
	TestEqual(TEXT("The engine refuses nothing"), Refusals.Num, 0);
	return true;
}

#endif
