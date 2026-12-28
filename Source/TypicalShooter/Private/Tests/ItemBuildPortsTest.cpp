// Ports of a base: which face takes which role, turned with the item (ItemUpgrades R5). Pure logic, no world.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemBuildPortsRotationTest, "TypicalShooter.ItemBuild.Ports.TurnWithTheItem", ItemBuildFixture::Flags)
bool FItemBuildPortsRotationTest::RunTest(const FString& Parameters)
{
	FItemBuild_ItemFragment Base;
	Base.Ports = { ItemBuildFixture::Port(EHexFace::TopLeft, TEXT("Power")), ItemBuildFixture::Port(EHexFace::Right, TEXT("Ammo")) };

	const FItemPort* Power = Base.FindPort(EHexFace::TopLeft, 0);
	TestTrue(TEXT("Unrotated: the port is on its face"), Power && Power->Role == ItemBuildFixture::Role(TEXT("Power")));
	TestNull(TEXT("A face without a port takes nothing"), Base.FindPort(EHexFace::Left, 0));

	const FItemPort* Turned = Base.FindPort(EHexFace::TopRight, 1);
	TestTrue(TEXT("One step clockwise: top left becomes top right"), Turned && Turned->Role == ItemBuildFixture::Role(TEXT("Power")));
	TestNull(TEXT("... and leaves the old face"), Base.FindPort(EHexFace::TopLeft, 1));
	const FItemPort* Wrapped = Base.FindPort(EHexFace::Right, 2);
	TestTrue(TEXT("Two steps wrap past the last face"), Wrapped && Wrapped->Role == ItemBuildFixture::Role(TEXT("Power")));
	return true;
}

#endif
