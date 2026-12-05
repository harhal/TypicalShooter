// Tests for the interaction candidate name (Docs/Features/Interaction.md, R5): IPlayerInteractive::GetInteractionName,
// the container's DisplayName and the fallback to the actor name.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InteractionComponent.h"
#include "ItemsContainer.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionNameTest, "TypicalShooter.Interaction.Name", ShootingTest::Flags)
bool FInteractionNameTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture;
	AItemsContainer* Container = Fixture.World->SpawnActor<AItemsContainer>();

	TestEqual(TEXT("Container has a default name"), IPlayerInteractive::Execute_GetInteractionName(Container).ToString(),
		FString(TEXT("Container")));

	Container->DisplayName = FText::FromString(TEXT("Hell Crate"));
	TestEqual(TEXT("Configured name"), UInteractionComponent::GetCandidateName(Container).ToString(), FString(TEXT("Hell Crate")));

	Container->DisplayName = FText::GetEmpty();
	TestEqual(TEXT("Empty name falls back to the actor name"), UInteractionComponent::GetCandidateName(Container).ToString(),
		Container->GetActorNameOrLabel());

	TestTrue(TEXT("No actor: empty"), UInteractionComponent::GetCandidateName(nullptr).IsEmpty());
	return true;
}

#endif
