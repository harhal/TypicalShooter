// Tests for the lobby's rules (GameLoop R2): no starting items, no inventory, no enemy waves, empty hands and no combat
// HUD in the lobby map only.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/GameLoopRules.h"
#include "GameLoop/GameLoopSettings.h"
#include "Tests/ShootingTestFixture.h"

namespace GameLoopLobbyRulesTest
{
	/** Makes LobbyMap name Map for one test. */
	struct FLobbyScope
	{
		UGameLoopSettings* Settings = GetMutableDefault<UGameLoopSettings>();
		FSoftObjectPath OldLobby = Settings->LobbyMap;

		explicit FLobbyScope(const FString& Map) { Settings->LobbyMap = FSoftObjectPath(Map); }
		~FLobbyScope() { Settings->LobbyMap = OldLobby; }
	};

	FString GetMapPath(const UWorld& World)
	{
		const FString Package = World.GetOutermost()->GetName();
		return Package + TEXT(".") + FPackageName::GetShortName(Package);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopLobbyRulesTest, "TypicalShooter.GameLoop.Lobby.Rules", ShootingTest::Flags)
bool FGameLoopLobbyRulesTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopLobbyRulesTest;
	const ShootingTest::FWorldFixture F(true);
	{
		const FLobbyScope Scope(TEXT("/Game/Elsewhere/Lvl_OtherLobby.Lvl_OtherLobby"));
		TestFalse(TEXT("Another map is no lobby"), GameLoopRules::IsLobby(F.World));
		TestTrue(TEXT("Elsewhere: starting items"), GameLoopRules::ShouldGrantStartingItems(F.World));
		TestTrue(TEXT("Elsewhere: inventory"), GameLoopRules::CanOpenInventory(F.World));
		TestTrue(TEXT("Elsewhere: enemy waves"), GameLoopRules::AllowsEnemyWaves(F.World));
		TestTrue(TEXT("Elsewhere: a weapon in hand"), GameLoopRules::ShowsHeldWeapon(F.World));
		TestTrue(TEXT("Elsewhere: first person arms"), GameLoopRules::ShowsFirstPersonArms(F.World));
		TestTrue(TEXT("Elsewhere: the combat HUD"), GameLoopRules::ShowsCombatHud(F.World));
	}
	{
		const FLobbyScope Scope(GetMapPath(*F.World));
		TestTrue(TEXT("The lobby map is the lobby"), GameLoopRules::IsLobby(F.World));
		TestFalse(TEXT("Lobby: no starting items (no attacks)"), GameLoopRules::ShouldGrantStartingItems(F.World));
		TestFalse(TEXT("Lobby: no inventory"), GameLoopRules::CanOpenInventory(F.World));
		TestFalse(TEXT("Lobby: no enemy waves"), GameLoopRules::AllowsEnemyWaves(F.World));
		TestFalse(TEXT("Lobby: empty hands"), GameLoopRules::ShowsHeldWeapon(F.World));
		TestFalse(TEXT("Lobby: no first person arms"), GameLoopRules::ShowsFirstPersonArms(F.World));
		TestFalse(TEXT("Lobby: no combat HUD"), GameLoopRules::ShowsCombatHud(F.World));
	}
	{
		const FLobbyScope Scope{FString()};
		TestFalse(TEXT("No lobby set: never the lobby"), GameLoopRules::IsLobby(F.World));
	}
	TestFalse(TEXT("No world: no lobby"), GameLoopRules::IsLobby(nullptr));
	return true;
}

#endif
