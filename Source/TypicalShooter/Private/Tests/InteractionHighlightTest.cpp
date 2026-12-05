// Tests for InteractionHighlight::Apply: visible primitives of the target render into custom depth with the outline
// stencil, collision shapes are untouched, turning it off restores both.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Interaction/InteractionHighlight.h"
#include "Tests/ShootingTestFixture.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionHighlightTest, "TypicalShooter.Interaction.Highlight", ShootingTest::Flags)
bool FInteractionHighlightTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture Fixture;
	AActor* Target = Fixture.World->SpawnActor<AActor>();
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Target);
	Target->SetRootComponent(Mesh);
	Mesh->RegisterComponent();
	USphereComponent* Collision = NewObject<USphereComponent>(Target);
	Collision->SetupAttachment(Mesh);
	Collision->RegisterComponent();

	InteractionHighlight::Apply(Target, true);
	TestTrue(TEXT("Mesh renders custom depth"), Mesh->bRenderCustomDepth);
	TestEqual(TEXT("Mesh stencil"), Mesh->CustomDepthStencilValue, InteractionHighlight::StencilValue);
	TestFalse(TEXT("Collision shape untouched"), Collision->bRenderCustomDepth);

	InteractionHighlight::Apply(Target, false);
	TestFalse(TEXT("Highlight off"), Mesh->bRenderCustomDepth);
	TestEqual(TEXT("Stencil cleared"), Mesh->CustomDepthStencilValue, 0);

	InteractionHighlight::Apply(nullptr, true);
	return true;
}

#endif
