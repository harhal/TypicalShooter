// Tests for the action shown in the interaction list (Docs/Features/Interaction.md, R10): each interactive kind says
// what E does ("OPEN · Container", "TRADE · ...") through IPlayerInteractive::GetInteractionType.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "InteractionComponent.h"
#include "ItemsContainer.h"
#include "LevelGen/LevelExit.h"
#include "LevelGen/Rooms/LevelMechanism.h"
#include "LevelGen/Rooms/Puzzles/ArenaButtonTrigger.h"
#include "LevelGen/Rooms/LevelShopOffer.h"
#include "Tests/ShootingTestFixture.h"

namespace InteractionActionTest
{
	FString TypeOf(AActor* Actor)
	{
		return UInteractionComponent::GetActionLabel(IPlayerInteractive::Execute_GetInteractionType(Actor)).ToString();
	}

	FString ExpectedLabel(AActor* Actor, const TCHAR* Action)
	{
		return FString::Printf(TEXT("%s · %s"), Action, *UInteractionComponent::GetCandidateName(Actor).ToString());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FInteractionActionTest, "TypicalShooter.Interaction.ActionLabel", ShootingTest::Flags)
bool FInteractionActionTest::RunTest(const FString& Parameters)
{
	using namespace InteractionActionTest;
	const ShootingTest::FWorldFixture Fixture;
	UWorld& World = *Fixture.World;
	AItemsContainer* Container = World.SpawnActor<AItemsContainer>();
	ALevelShopOffer* Offer = World.SpawnActor<ALevelShopOffer>(FVector(0.f, 300.f, 0.f), FRotator::ZeroRotator);
	ALevelMechanism* Mechanism = World.SpawnActor<ALevelMechanism>(FVector(0.f, 600.f, 0.f), FRotator::ZeroRotator);
	AArenaButtonTrigger* Button = World.SpawnActor<AArenaButtonTrigger>(FVector(0.f, 900.f, 0.f), FRotator::ZeroRotator);
	ALevelExit* Exit = World.SpawnActor<ALevelExit>(FVector(0.f, 1200.f, 0.f), FRotator::ZeroRotator);

	TestEqual(TEXT("Container: open"), TypeOf(Container), FString(TEXT("OPEN")));
	TestEqual(TEXT("Shop offer: trade"), TypeOf(Offer), FString(TEXT("TRADE")));
	TestEqual(TEXT("Mechanism: power"), TypeOf(Mechanism), FString(TEXT("POWER")));
	TestEqual(TEXT("Puzzle button: press"), TypeOf(Button), FString(TEXT("PRESS")));
	TestEqual(TEXT("Level exit: enter"), TypeOf(Exit), FString(TEXT("ENTER")));

	TestEqual(TEXT("Row label: action, then name"), UInteractionComponent::GetCandidateLabel(Container).ToString(), ExpectedLabel(Container, TEXT("OPEN")));
	TestEqual(TEXT("Shop row label"), UInteractionComponent::GetCandidateLabel(Offer).ToString(), ExpectedLabel(Offer, TEXT("TRADE")));
	TestTrue(TEXT("No action: the name alone"), UInteractionComponent::GetActionLabel(EInteractionType::None).IsEmpty());
	TestTrue(TEXT("No actor: empty"), UInteractionComponent::GetCandidateLabel(nullptr).IsEmpty());
	return true;
}

#endif
