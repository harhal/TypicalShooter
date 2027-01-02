// Tests for the key card (BossArena R8, R9, R11): taken once by anybody, and only from the floor, then it powers what is
// linked to it for good; a client takes nothing by itself, one that joins later sees the state at once.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SphereComponent.h"
#include "KeyCardTestActors.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "ShootingTestFixture.h"

namespace KeyCardPickUpTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;

	ULevelStateComponent* MakeObject(UWorld& World)
	{
		AActor* Actor = World.SpawnActor<AActor>();
		ULevelStateComponent* State = NewObject<ULevelStateComponent>(Actor);
		State->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
		State->RegisterComponent();
		return State;
	}

	using EState = ELevelKeyCardState;
	using FTold = AKeyCardTestCard::FTold;

	bool IsInReach(const ALevelKeyCard& Card)
	{
		return Card.FindComponentByClass<USphereComponent>()->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardPickUpServerTest, "TypicalShooter.KeyCard.PickUp.Server", KeyCardPickUpTest::Flags)
bool FKeyCardPickUpServerTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardPickUpTest;
	ShootingTest::FWorldFixture Fixture(true);
	AKeyCardTestCard* Card = Fixture.World->SpawnActor<AKeyCardTestCard>();
	ULevelStateComponent* First = MakeObject(*Fixture.World);
	ULevelStateComponent* Second = MakeObject(*Fixture.World);
	First->AddSource(Card->GetStates());
	Second->AddSource(Card->GetStates());

	TestTrue(TEXT("Before it is on the floor: out of reach"), Card->GetCardState() == EState::OnBoss && !IsInReach(*Card));
	IPlayerInteractive::Execute_Interact(Card, EInteractionType::PickUp);
	TestFalse(TEXT("Not to be taken yet"), Card->IsTaken());

	Card->Fall(FVector(100.0, 0.0, 0.0), 0.0);
	IPlayerInteractive::Execute_Interact(Card, EInteractionType::PickUp);
	TestTrue(TEXT("Nor on its way down"), Card->GetCardState() == EState::Falling && !IsInReach(*Card));
	Fixture.Tick(1.f);
	TestTrue(TEXT("Down: it lies there, in reach, seen"), Card->GetCardState() == EState::Lying && IsInReach(*Card) && !Card->IsHidden());
	TestEqual(TEXT("TAKE · its name"), UInteractionComponent::GetCandidateLabel(Card).ToString(), FString(TEXT("TAKE · Key card")));
	TestTrue(TEXT("The exits wait"), !First->CanUse() && !Second->CanUse());

	IPlayerInteractive::Execute_Interact(Card, EInteractionType::PickUp);
	TestTrue(TEXT("Taken"), Card->IsTaken());
	TestTrue(TEXT("Every exit is ready"), First->CanUse() && Second->CanUse());
	TestTrue(TEXT("Out of reach, hidden, still there"), IsValid(Card) && !IsInReach(*Card) && Card->IsHidden());

	IPlayerInteractive::Execute_Interact(Card, EInteractionType::PickUp);
	Fixture.Tick(1.f);
	TestTrue(TEXT("Taken for good"), Card->IsTaken() && First->CanUse());
	TestTrue(TEXT("Its blueprint is told each state once"), Card->Told == TArray<FTold>({{EState::OnBoss, true}, {EState::Falling, false}, {EState::Lying, false}, {EState::Taken, false}}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardPickUpClientTest, "TypicalShooter.KeyCard.PickUp.Client", KeyCardPickUpTest::Flags)
bool FKeyCardPickUpClientTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardPickUpTest;
	ShootingTest::FWorldFixture Fixture(true);
	const ALevelKeyCard* Default = GetDefault<AKeyCardTestCard>();
	TestTrue(TEXT("Replicated to everybody, with its state"),
		Default->GetIsReplicated() && Default->bAlwaysRelevant && Default->GetStates()->GetIsReplicated());

	AKeyCardTestCard* Card = Fixture.World->SpawnActor<AKeyCardTestCard>();
	Card->Fall(FVector::ZeroVector, 0.0);
	Fixture.Tick(1.f);
	Card->SetRole(ROLE_SimulatedProxy);
	IPlayerInteractive::Execute_Interact(Card, EInteractionType::PickUp);
	TestFalse(TEXT("A client does not take it by itself"), Card->IsTaken());

	// A card already taken when the player joins: its state comes before BeginPlay.
	AKeyCardTestCard* Late = Fixture.World->SpawnActorDeferred<AKeyCardTestCard>(AKeyCardTestCard::StaticClass(), FTransform::Identity);
	Late->Take();
	Late->FinishSpawning(FTransform::Identity);
	TestTrue(TEXT("Seen taken at once"), Late->Told == TArray<FTold>({{EState::Taken, true}}));
	TestTrue(TEXT("Out of reach, hidden"), !IsInReach(*Late) && Late->IsHidden());
	return true;
}

#endif
