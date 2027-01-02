// Tests for the key card on a boss (BossArena R7a-R7e): it hangs on his mount, seen and out of reach, comes off some time after he
// is down, falls in an arc and lies within reach; a boss gone without a death leaves it too, and a heap on it makes it move.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SphereComponent.h"
#include "KeyCardTestActors.h"
#include "ScrapTestFixture.h"

namespace KeyCardWornTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	using EState = ELevelKeyCardState;

	/** A boss on a wide floor with his card. */
	struct FBossScene
	{
		ShootingTest::FWorldFixture Fixture{true};
		AKeyCardTestBoss* Boss = nullptr;
		AKeyCardTestCard* Card = nullptr;

		explicit FBossScene(const float Yaw = 0.f)
		{
			EnemiesTest::SpawnFloor(Fixture);
			Boss = Fixture.World->SpawnActor<AKeyCardTestBoss>(FVector(0.0, 0.0, 100.0), FRotator(0.0, Yaw, 0.0));
			FKeyCardArena Arena;
			Arena.Geometry.TileSize = 4000.f;
			Arena.Geometry.LayerHeight = 600.f;
			Arena.Cells.Add(FLevelCell());
			Arena.SpawnPoints = {FVector(-500.0, 0.0, 0.0)};
			Card = Fixture.World->SpawnActorDeferred<AKeyCardTestCard>(AKeyCardTestCard::StaticClass(), Boss->Mount->GetComponentTransform());
			Card->HangOn(*Boss->Mount, Arena);
			Card->FinishSpawning(Boss->Mount->GetComponentTransform());
			EnemiesTest::WaitUntilAppeared(Fixture);
		}

		bool IsInReach() const { return Card->FindComponentByClass<USphereComponent>()->GetCollisionEnabled() != ECollisionEnabled::NoCollision; }
		void KillBoss() const { EnemiesTest::Hit(Boss, 10000.f); }
		bool IsOnFloorAt(const FVector& Place) const { return Card->GetActorLocation().Equals(Place, 2.0); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardWornFightTest, "TypicalShooter.KeyCard.Worn.Fight", KeyCardWornTest::Flags)
bool FKeyCardWornFightTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardWornTest;
	const FBossScene Scene;
	TestTrue(TEXT("On him, seen, out of reach"), Scene.Card->GetCardState() == EState::OnBoss && !Scene.Card->IsHidden() && !Scene.IsInReach());
	Scene.Boss->SetActorLocationAndRotation(FVector(300.0, 200.0, 100.0), FRotator(0.0, 90.0, 0.0));
	TestTrue(TEXT("It goes where his mount goes"), Scene.Card->GetActorTransform().Equals(Scene.Boss->Mount->GetComponentTransform(), 0.1));
	IPlayerInteractive::Execute_Interact(Scene.Card, EInteractionType::PickUp);
	TestFalse(TEXT("Not to be taken from him"), Scene.Card->IsTaken());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardWornFallsTest, "TypicalShooter.KeyCard.Worn.Falls", KeyCardWornTest::Flags)
bool FKeyCardWornFallsTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardWornTest;
	FBossScene Scene(90.f);
	const FVector Chest = Scene.Boss->Mount->GetComponentLocation();
	Scene.KillBoss();
	Scene.Fixture.Tick(0.3f);
	TestTrue(TEXT("He is down, it still holds on"), Scene.Boss->IsDead() && Scene.Card->GetCardState() == EState::OnBoss);
	Scene.Fixture.Tick(0.45f);
	TestTrue(TEXT("Then it comes off: on the way, out of reach"), Scene.Card->GetCardState() == EState::Falling && !Scene.IsInReach() && !Scene.Card->GetAttachParentActor());
	TestTrue(TEXT("... through the air"), Scene.Card->GetActorLocation().Z > 20.0 && !Scene.Card->GetActorLocation().Equals(Chest, 10.0));
	Scene.Fixture.Tick(0.6f);
	TestTrue(TEXT("It lies where his blueprint throws it, in his own axes"), Scene.Card->GetCardState() == EState::Lying && Scene.IsOnFloorAt(FVector(0.0, 150.0, 0.0)));
	TestTrue(TEXT("... in reach, seen, as big as it is"), Scene.IsInReach() && !Scene.Card->IsHidden() && Scene.Card->GetActorScale3D().Equals(FVector::OneVector, 0.001));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardWornGoneTest, "TypicalShooter.KeyCard.Worn.BossGone", KeyCardWornTest::Flags)
bool FKeyCardWornGoneTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardWornTest;
	for (const bool bKilled : {false, true})
	{
		FBossScene Scene;
		const FString What = bKilled ? TEXT("Gone right after his death: ") : TEXT("Gone without a death: ");
		if (bKilled)
		{
			Scene.KillBoss();
		}
		Scene.Boss->Destroy();
		TestTrue(What + TEXT("the card is left and falls"), IsValid(Scene.Card) && Scene.Card->GetCardState() == EState::Falling);
		Scene.Fixture.Tick(0.7f);
		TestTrue(What + TEXT("it lies beside his place"), Scene.Card->GetCardState() == EState::Lying && Scene.IsInReach() && Scene.IsOnFloorAt(FVector(150.0, 0.0, 0.0)));
	}
	FBossScene Odd;
	Odd.Boss->SetActorLocation(FVector(0.0, 0.0, -8000.0));
	Odd.Boss->Destroy();
	Odd.Fixture.Tick(0.7f);
	TestTrue(TEXT("Gone deep under the level: it lies in the arena"), Odd.Card->GetCardState() == EState::Lying && Odd.IsOnFloorAt(FVector(-500.0, 0.0, 0.0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardWornHeapTest, "TypicalShooter.KeyCard.Worn.UnderHeap", KeyCardWornTest::Flags)
bool FKeyCardWornHeapTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardWornTest;
	const ScrapTest::FSettingsScope Scrap;
	FBossScene Scene;
	UKeyCardMountComponent* Mount = Scene.Boss->Mount;
	Mount->GetLetGoDelegate().Broadcast();
	Scene.Fixture.Tick(0.7f);
	const FVector Before = Scene.Card->GetActorLocation();
	Mount->GetLetGoDelegate().Broadcast();
	TestTrue(TEXT("Nothing came over it: it stays"), Scene.Card->GetCardState() == EState::Lying);

	UScrapPileSubsystem* Piles = Scene.Fixture.World->GetSubsystem<UScrapPileSubsystem>();
	if (!TestTrue(TEXT("A heap on it"), Piles->Leave(1.f, Before + FVector(0.0, 0.0, 50.0), 0.0) && Piles->GetPiles().Num() == 1))
	{
		return false;
	}
	const FVector Heap = Piles->GetPiles()[0]->GetActorLocation();
	Mount->GetLetGoDelegate().Broadcast();
	Scene.Fixture.Tick(0.7f);
	TestTrue(TEXT("It comes out from under it"), Scene.Card->GetCardState() == EState::Lying && KeyCardLanding::IsClear(Scene.Card->Landing, Scene.Card->GetActorLocation(), {Heap}));

	IPlayerInteractive::Execute_Interact(Scene.Card, EInteractionType::PickUp);
	Mount->GetLetGoDelegate().Broadcast();
	TestTrue(TEXT("Taken: nothing moves it"), Scene.Card->IsTaken());
	return true;
}

#endif
