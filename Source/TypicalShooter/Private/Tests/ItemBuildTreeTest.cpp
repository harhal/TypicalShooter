// The tree of upgrades: roles at ports, chains, shared upgrades, cycles, depth (ItemUpgrades R6-R8). Pure logic, no world.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace ItemBuildTreeTest
{
	using namespace ItemBuildFixture;

	/** "item<parent item" per node, in order. */
	FString Print(const TArray<FItemUpgradeNode>& Nodes)
	{
		return FString::JoinBy(Nodes, TEXT(" "), [&Nodes](const FItemUpgradeNode& Node)
		{
			return Node.Parent == INDEX_NONE ? FString::FromInt(Node.Item) : FString::Printf(TEXT("%d<%d"), Node.Item, Nodes[Node.Parent].Item);
		});
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildTreeRolesTest, "TypicalShooter.ItemBuild.Tree.RoleMustMatchThePort", ItemBuildFixture::Flags)
bool FItemBuildTreeRolesTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildTreeTest;
	const FItem Gun(nullptr, { Port(EHexFace::Right, TEXT("Power")), Port(EHexFace::Left, TEXT("Power")) });
	const FItem Battery(TEXT("Power"), {});
	const FItem Radiator(TEXT("Radiator"), {});
	const TArray<FItemBuildPlacement> Items = { Gun.At(0, 0), Battery.At(1, 0), Radiator.At(-1, 0), Battery.At(0, 1), Battery.At(2, 0) };
	TestEqual(TEXT("Only the battery at a power port: not the radiator there, not the battery at a closed face or further away"),
		Print(ItemUpgradeTree::Build(Items, 0, Deep)), FString(TEXT("0 1<0")));

	const TArray<FItemBuildPlacement> Turned = { Gun.At(0, 0, 1), Battery.At(1, 0), Battery.At(0, 1) };
	TestEqual(TEXT("A turned gun takes from the turned faces"), Print(ItemUpgradeTree::Build(Turned, 0, Deep)), FString(TEXT("0 2<0")));

	FItem Both(TEXT("Radiator"), {});
	Both.Build.Roles.AddTag(Role(TEXT("Power")));
	TestEqual(TEXT("An item of several roles fits a port of any of them"),
		Print(ItemUpgradeTree::Build(TArray<FItemBuildPlacement>{ Gun.At(0, 0), Both.At(1, 0) }, 0, Deep)), FString(TEXT("0 1<0")));

	const FItem Untagged(nullptr, { FItemPort() });
	const TArray<FItemBuildPlacement> NoRoles = { Untagged.At(0, 0), Untagged.At(1, 0) };
	TestEqual(TEXT("A missing role matches nothing"), Print(ItemUpgradeTree::Build(NoRoles, 0, Deep)), FString(TEXT("0")));
	TestTrue(TEXT("An item that is no part of a build has no tree"), ItemUpgradeTree::Build(TArray<FItemBuildPlacement>{ {} }, 0, Deep).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildTreeChainTest, "TypicalShooter.ItemBuild.Tree.ChainsAndSharedUpgrades", ItemBuildFixture::Flags)
bool FItemBuildTreeChainTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildTreeTest;
	// The battery lies at the power ports of both the gun and its rockets.
	const FItem Gun(nullptr, { Port(EHexFace::Right, TEXT("Ammo")), Port(EHexFace::BottomRight, TEXT("Power")) });
	const FItem Rockets(TEXT("Ammo"), { Port(EHexFace::BottomLeft, TEXT("Power")) });
	const FItem Battery(TEXT("Power"), {});
	const TArray<FItemBuildPlacement> Items = { Gun.At(0, 0), Rockets.At(1, 0), Battery.At(0, 1) };
	TestEqual(TEXT("An upgrade has its own upgrades, a shared one counts for each base"),
		Print(ItemUpgradeTree::Build(Items, 0, Deep)), FString(TEXT("0 1<0 2<0 2<1")));
	TestEqual(TEXT("A depth of one stops at the base's own ports"), Print(ItemUpgradeTree::Build(Items, 0, 1)), FString(TEXT("0 1<0 2<0")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildTreeCycleTest, "TypicalShooter.ItemBuild.Tree.NoItemUpgradesItself", ItemBuildFixture::Flags)
bool FItemBuildTreeCycleTest::RunTest(const FString& Parameters)
{
	using namespace ItemBuildTreeTest;
	const FItem Cell(TEXT("Power"), { Port(EHexFace::Right, TEXT("Power")), Port(EHexFace::Left, TEXT("Power")) });
	const TArray<FItemBuildPlacement> Items = { Cell.At(0, 0), Cell.At(1, 0), Cell.At(2, 0) };
	TestEqual(TEXT("Neighbours facing each other do not loop"), Print(ItemUpgradeTree::Build(Items, 0, Deep)), FString(TEXT("0 1<0 2<1")));
	return true;
}

#endif
