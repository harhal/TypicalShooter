// A room style must have a tile for every role its rooms are built of (BiomeSettings R8): a missing role is an error of
// the style (IsDataValid, -run=ValidateLevelTiles); arenas also need cover. In a level the piece is left out with a warning.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "TileTestContent.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelCorridorStyle.h"
#include "LevelGen/Rooms/LevelElevatorStyle.h"
#include "LevelGen/Rooms/LevelEncounter.h"
#include "LevelGen/Rooms/LevelShopStyle.h"
#include "LevelGen/Tiles/LevelTileRole.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTiles.h"
#include "LevelTileTestActors.h"
#include "LevelTileTestPieces.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Misc/DataValidation.h"

namespace LevelTilesStyleRolesTest
{
	void AddTile(ULevelTileSet& Set, const ELevelTileRole Role)
	{
		// Roles whose places need states (TileStates R13) have their own actors.
		Set.AddTile(Role, Role == ELevelTileRole::Door ? LevelTiles::GetPrefabClass(Role) : ALevelTileTestPiece::StaticClass());
	}

	bool HasError(const TArray<FLevelTileIssue>& Issues, const TCHAR* Text)
	{
		return Issues.ContainsByPredicate([Text](const FLevelTileIssue& Issue)
		{
			return Issue.Severity == ELevelTileIssueSeverity::Error && Issue.Message.Contains(Text);
		});
	}

	int32 CountErrors(const TArray<FLevelTileIssue>& Issues)
	{
		return Issues.FilterByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }).Num();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelTilesStyleRolesTest, "TypicalShooter.LevelTiles.StyleRoles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelTilesStyleRolesTest::RunTest(const FString& Parameters)
{
	using namespace LevelTilesStyleRolesTest;
	ULevelCorridorStyle* Corridor = NewObject<ULevelCorridorStyle>();
	TestTrue(TEXT("No tile set: an error"), HasError(LevelTileValidation::CheckStyle(*Corridor), TEXT("tile set")));

	ULevelTileSet* Set = NewObject<ULevelTileSet>();
	AddTile(*Set, ELevelTileRole::Floor);
	AddTile(*Set, ELevelTileRole::Wall);
	Corridor->TileSet = Set;
	TArray<FLevelTileIssue> Issues = LevelTileValidation::CheckStyle(*Corridor);
	for (const FLevelTileIssue& Issue : Issues)
	{
		AddInfo(Issue.Message);
	}
	TestTrue(TEXT("No doorway tile: an error"), HasError(Issues, TEXT("Doorway")));
	TestTrue(TEXT("... corner chamfer"), HasError(Issues, TEXT("ChamferCorner")));
	TestTrue(TEXT("... half chamfer"), HasError(Issues, TEXT("ChamferHalf")));
	TestTrue(TEXT("... elevator (stairs, ramps)"), HasError(Issues, TEXT("Elevator")));
	TestFalse(TEXT("Floor is there"), HasError(Issues, TEXT("Floor")));
	TestFalse(TEXT("A corridor needs no cover"), HasError(Issues, TEXT("Cover")));
	FDataValidationContext Context;
	TestEqual(TEXT("IsDataValid reports it"), Corridor->IsDataValid(Context), EDataValidationResult::Invalid);

	AddTile(*Set, ELevelTileRole::Doorway);
	AddTile(*Set, ELevelTileRole::ChamferCorner);
	TestTrue(TEXT("Both kinds of chamfer are needed"), HasError(LevelTileValidation::CheckStyle(*Corridor), TEXT("ChamferHalf")));
	AddTile(*Set, ELevelTileRole::ChamferHalf);
	AddTile(*Set, ELevelTileRole::Elevator);
	TestTrue(TEXT("Every style needs doors"), HasError(LevelTileValidation::CheckStyle(*Corridor), TEXT("Door tile")));
	AddTile(*Set, ELevelTileRole::Door);
	for (const ELevelSlotKind Kind : TEnumRange<ELevelSlotKind>())
	{
		if (Kind == ELevelSlotKind::ShopOffer)
		{
			continue;
		}
		const FString Name = LevelSlotObjects::GetKindName(Kind) + TEXT(" slot object");
		TestTrue(TEXT("A corridor hosts puzzles and mechanisms: ") + Name, HasError(LevelTileValidation::CheckStyle(*Corridor), *Name));
		ULevelSlotObject* Object = NewObject<ULevelSlotObject>();
		Object->Kind = Kind;
		Object->Prefab = TileTestContent::GetSlotPrefab(Kind);
		Set->AddSlotObject(Object);
	}
	TestEqual(TEXT("All the corridor's roles, no container: valid"), CountErrors(LevelTileValidation::CheckStyle(*Corridor)), 0);

	ULevelShopStyle* Shop = NewObject<ULevelShopStyle>();
	Shop->TileSet = Set;
	TestTrue(TEXT("A shop needs offers"), HasError(LevelTileValidation::CheckStyle(*Shop), TEXT("ShopOffer slot object")));
	TestFalse(TEXT("... and no puzzle triggers"), HasError(LevelTileValidation::CheckStyle(*Shop), TEXT("Target slot object")));
	TestTrue(TEXT("... and a tile to stand in"), HasError(LevelTileValidation::CheckStyle(*Shop), TEXT("Shop tile")));
	Set->AddTile(ELevelTileRole::Shop, ALevelTileTestSmallShop::StaticClass());
	Shop->BatteryOffers = 1;
	Shop->bSoulOffer = true;
	TestTrue(TEXT("... with a slot for each of the goods"), HasError(LevelTileValidation::CheckStyle(*Shop), TEXT("2 ShopOffer slots for 3 goods")));
	Shop->BatteryOffers = 0;
	TestFalse(TEXT("... an item and a soul fit two"), HasError(LevelTileValidation::CheckStyle(*Shop), TEXT("ShopOffer slots")));

	ULevelElevatorStyle* Elevator = NewObject<ULevelElevatorStyle>();
	Elevator->TileSet = Set;
	TestTrue(TEXT("An elevator needs a cab"), HasError(LevelTileValidation::CheckStyle(*Elevator), TEXT("ElevatorCab")));
	AddTile(*Set, ELevelTileRole::ElevatorCab);
	TestEqual(TEXT("... then it is valid (its reward is given out by the exit)"), CountErrors(LevelTileValidation::CheckStyle(*Elevator)), 0);

	ULevelRoomStyle* RewardRoom = NewObject<ULevelRoomStyle>();
	RewardRoom->TileSet = Set;
	TestTrue(TEXT("A reward room needs a reward point"), HasError(LevelTileValidation::CheckStyle(*RewardRoom), TEXT("RewardPoint")));

	ULevelArenaStyle* Arena = NewObject<ULevelArenaStyle>();
	Arena->TileSet = Set;
	TestTrue(TEXT("An arena needs a reward point"), HasError(LevelTileValidation::CheckStyle(*Arena), TEXT("RewardPoint")));
	AddTile(*Set, ELevelTileRole::RewardPoint);
	TestTrue(TEXT("An arena needs cover"), HasError(LevelTileValidation::CheckStyle(*Arena), TEXT("Cover")));
	AddTile(*Set, ELevelTileRole::Cover);
	TestTrue(TEXT("An arena needs pillars"), HasError(LevelTileValidation::CheckStyle(*Arena), TEXT("Pillar")));
	AddTile(*Set, ELevelTileRole::Pillar);
	TestTrue(TEXT("An arena needs a spawn point tile"), HasError(LevelTileValidation::CheckStyle(*Arena), TEXT("SpawnPoint")));
	TestTrue(TEXT("An arena needs an encounter"), HasError(LevelTileValidation::CheckStyle(*Arena), TEXT("encounter")));
	TestFalse(TEXT("A corridor needs no encounter"), HasError(LevelTileValidation::CheckStyle(*Corridor), TEXT("encounter")));
	AddTile(*Set, ELevelTileRole::SpawnPoint);
	Arena->Encounter = NewObject<ULevelEncounter>();
	TestEqual(TEXT("... then it is valid"), CountErrors(LevelTileValidation::CheckStyle(*Arena)), 0);
	Set->AddTile(ELevelTileRole::RewardPoint, ALevelTileTestBarePodium::StaticClass());
	auto HasLampWarning = [&Arena]()
	{
		return LevelTileValidation::CheckStyle(*Arena).ContainsByPredicate([](const FLevelTileIssue& Issue)
		{
			return Issue.Severity == ELevelTileIssueSeverity::Warning && Issue.Message.Contains(TEXT("power lamps"));
		});
	};
	TestTrue(TEXT("A reward point without power lamps: a warning"), HasLampWarning());
	TestEqual(TEXT("... but no error (TileStates R38e)"), CountErrors(LevelTileValidation::CheckStyle(*Arena)), 0);
	Set->Roles.FindByPredicate([](const FLevelTileSetRole& Role) { return Role.Role == ELevelTileRole::RewardPoint; })->Entries.Last().TileClass
		= ALevelTileTestRewardPodium::StaticClass();
	TestFalse(TEXT("With them: none"), HasLampWarning());
	TestTrue(TEXT("A spawn point tile in a corridor's set is never placed: a warning"), LevelTileValidation::CheckStyle(*Corridor).ContainsByPredicate(
		[](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Warning && Issue.Message.Contains(TEXT("SpawnPoint")); }));
	return true;
}

#endif
