// The rebirth slot (ItemUpgrades R25): its item keeps the character alive after a lethal hit, once a level.

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameLoop/RebirthComponent.h"
#include "GameLoop/RunSession.h"
#include "Tests/GameLoopPlayerFixture.h"
#include "Tests/MovementJumpFixture.h"
#include "Tests/RunBuildTestFixture.h"

namespace GameLoopRebirthTest
{
	using namespace ItemBuildFixture;

	/** Comes back with 40 % of the health. */
	FItem MakeRebirth()
	{
		FItem Item(TEXT("Rebirth"), { Port(EHexFace::Right, TEXT("Power")) });
		Item.Own(TEXT("RebirthHealth"), 40.f);
		return Item;
	}

	/** A mortal player (MaxHealth 50) with an inventory whose only slot is the rebirth one in the centre. */
	struct FReborn : GameLoopPlayerFixture::FPlayer
	{
		UInventoryComponent* Inventory = nullptr;
		TSharedRef<int32> Depleted = MakeShared<int32>(0);

		explicit FReborn(const ShootingTest::FWorldFixture& F) : FPlayer(GameLoopPlayerFixture::Spawn(F))
		{
			AActor* Actor = Asc->GetOwner();
			Inventory = MovementJumpTest::AddInventory(*Actor, TEXT("Rebirth"));
			NewObject<URebirthComponent>(Actor)->RegisterComponent();
			Health->GetDepletedDelegate().AddLambda([Counter = Depleted] { ++*Counter; });
			Life->SetMortal(true);
		}

		UInventoryItem* Put(const FItem& Item, const int32 Q = 0) const { return Inventory->AddItem(Manifest(Item), FHhAxialCoord(Q, 0)); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthLethalTest, "TypicalShooter.GameLoop.Rebirth.SurvivesALethalHit", ItemBuildFixture::Flags)
bool FGameLoopRebirthLethalTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	P.Put(MakeRebirth());
	P.Hit(10.f);
	TestEqual(TEXT("A hit that does not kill is a usual one"), P.Value(), 40.f);
	P.Hit(500.f);
	TestFalse(TEXT("A lethal hit does not kill"), P.Life->IsDead());
	TestEqual(TEXT("The item's share of the health"), P.Value(), 20.f);
	TestEqual(TEXT("Nobody hears of a death"), *P.Depleted, 0);
	F.Tick(0.1f);
	TestEqual(TEXT("... and it stays so"), P.Value(), 20.f);
	P.Hit(500.f);
	TestTrue(TEXT("The second lethal hit kills"), P.Life->IsDead());
	TestEqual(TEXT("... once"), *P.Died, 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthLevelTest, "TypicalShooter.GameLoop.Rebirth.OnceALevel", ItemBuildFixture::Flags)
bool FGameLoopRebirthLevelTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	P.Put(MakeRebirth());
	P.Hit(500.f);
	URunSession::Get(F.World)->BeginLevel();
	P.Hit(500.f);
	TestFalse(TEXT("The next level brings it back"), P.Life->IsDead());
	TestEqual(TEXT("... with the same share"), P.Value(), 20.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthSwapTest, "TypicalShooter.GameLoop.Rebirth.AnotherItemDoesNotRenewIt", ItemBuildFixture::Flags)
bool FGameLoopRebirthSwapTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	UInventoryItem* First = P.Put(MakeRebirth());
	P.Hit(500.f);
	P.Inventory->DestroyItem(First);
	P.Put(MakeRebirth());
	P.Hit(500.f);
	TestTrue(TEXT("The slot is spent, not the item"), P.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthEmptyTest, "TypicalShooter.GameLoop.Rebirth.NothingWithoutTheItem", ItemBuildFixture::Flags)
bool FGameLoopRebirthEmptyTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn Empty(F);
	Empty.Hit(500.f);
	TestTrue(TEXT("An empty slot: a usual death"), Empty.Life->IsDead());

	const FReborn Wrong(F);
	FItem Shield(TEXT("Shield"), {});
	Shield.Own(TEXT("RebirthHealth"), 40.f);
	Wrong.Put(Shield);
	Wrong.Hit(500.f);
	TestTrue(TEXT("An item of another kind does not work there"), Wrong.Life->IsDead());

	const FReborn Leaves(F);
	Leaves.Put(MakeRebirth());
	Leaves.Life->Die();
	TestTrue(TEXT("Clocking out is final"), Leaves.Life->IsDead());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthUpgradeTest, "TypicalShooter.GameLoop.Rebirth.UpgradesWork", ItemBuildFixture::Flags)
bool FGameLoopRebirthUpgradeTest::RunTest(const FString& Parameters)
{
	using namespace GameLoopRebirthTest;
	const ShootingTest::FWorldFixture F(true);
	const FReborn P(F);
	FItem Upgrade(TEXT("Power"), {});
	Upgrade.Give(TEXT("RebirthHealth"), 20.f);
	P.Put(MakeRebirth());
	P.Put(Upgrade, 1);
	P.Hit(500.f);
	TestEqual(TEXT("An upgrade adds to the share"), P.Value(), 30.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGameLoopRebirthBuilderTest, "TypicalShooter.GameLoop.Rebirth.ExitBeginsALevel", ItemBuildFixture::Flags)
bool FGameLoopRebirthBuilderTest::RunTest(const FString& Parameters)
{
	ShootingTest::FWorldFixture F(true);
	const RunBuildTest::FRun Run;
	const ALevelRoomsBuilder* Builder = RunBuildTest::SpawnBuilder(*F.World, Run.Definition, nullptr, 7);
	int32 Levels = 0;
	URunSession::Get(F.World)->GetLevelBegunDelegate().AddLambda([&Levels] { ++Levels; });
	RunBuildTest::UseFirstExit(F, *Builder);
	TestEqual(TEXT("The players are on the second level"), Builder->GetRunLevelNumber(), 2);
	TestEqual(TEXT("... and the session tells of it once"), Levels, 1);
	return true;
}

#endif
