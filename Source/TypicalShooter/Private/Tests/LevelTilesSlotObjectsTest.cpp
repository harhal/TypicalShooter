// Slot objects (BiomeSettings R18): what stands in slots is not a tile - a set holds it in a list of its own, picked by kind
// and weight; checked by its actor class. Bare world.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "LevelTileTestActors.h"
#include "RunBuildTestFixture.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelTileValidation.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesSlotObjectsTest, "TypicalShooter.LevelTiles.SlotObjects", RunBuildTest::Flags)
bool FLevelTilesSlotObjectsTest::RunTest(const FString& Parameters)
{
	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	const ULevelSlotObject* Rare = LevelBiomeTest::MakeSlotObject(ELevelSlotKind::Button, ALevelTileTestButton::StaticClass());
	const ULevelSlotObject* Common = LevelBiomeTest::MakeSlotObject(ELevelSlotKind::Button);
	const ULevelSlotObject* Never = LevelBiomeTest::MakeSlotObject(ELevelSlotKind::Target);
	Set->AddSlotObject(Rare, 1.f);
	Set->AddSlotObject(Common, 3.f);
	Set->AddSlotObject(Never, 0.f);
	TestTrue(TEXT("Not a tile of the set"), Set->GetTiles().IsEmpty());
	int32 Rares = 0;
	constexpr int32 Picks = 400;
	for (int32 Seed = 0; Seed < Picks; ++Seed)
	{
		const ULevelSlotObject* Picked = LevelSlotObjects::Pick(*Set, ELevelSlotKind::Button, Seed);
		TestTrue(TEXT("The same seed picks the same"), Picked && Picked == LevelSlotObjects::Pick(*Set, ELevelSlotKind::Button, Seed));
		Rares += Picked == Rare ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("By weight: about a quarter (%d of %d)"), Rares, Picks), Rares > Picks / 6 && Rares < Picks / 3);
	TestNull(TEXT("Weight 0 is never picked"), LevelSlotObjects::Pick(*Set, ELevelSlotKind::Target, 1));
	TestFalse(TEXT("None of that kind"), LevelSlotObjects::HasObject(*Set, ELevelSlotKind::Mechanism));

	const FLevelRoomGeometry Geometry = FLevelRoomGeometry::FromSettings();
	ShootingTest::FWorldFixture Fixture(true);
	for (const ELevelSlotKind Kind : TEnumRange<ELevelSlotKind>())
	{
		const FString Name = LevelSlotObjects::GetKindName(Kind);
		const ULevelSlotObject* Wrong = LevelBiomeTest::MakeSlotObject(Kind, ALevelTileTestSpawnHatch::StaticClass());
		TestTrue(Name + TEXT(": another actor's prefab is an error"), LevelSlotObjects::CheckInWorld(*Fixture.World, *Wrong, Geometry).ContainsByPredicate(
			[](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(TEXT("must be a")); }));
		for (const FLevelTileIssue& Issue : LevelSlotObjects::CheckInWorld(*Fixture.World, *LevelBiomeTest::MakeSlotObject(Kind), Geometry))
		{
			AddError(Name + TEXT(": ") + Issue.Message);
		}
	}
	return true;
}

#endif
