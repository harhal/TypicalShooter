// The container's own root: without one the engine picks a component at every spawn and warns.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ItemsContainer.h"
#include "Components/SphereComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemsContainerRootTest, "TypicalShooter.Inventory.Core.ContainerHasRoot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FItemsContainerRootTest::RunTest(const FString& Parameters)
{
	const AItemsContainer* Container = GetDefault<AItemsContainer>();
	TestTrue(TEXT("The interaction sphere is the root"), Container->GetRootComponent() == Container->SphereCollision);
	return true;
}

#endif
