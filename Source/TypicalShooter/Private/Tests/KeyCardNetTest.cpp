// The key card over the network (BossArena R7b, R11), Play In Editor on Lvl_TestSandbox as a listen server with a client: everybody
// sees it on the boss, falling, lying in the same place, and gone once a client takes it; so does who joins in each of these.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SphereComponent.h"
#include "EngineUtils.h"
#include "KeyCardBossTestFixture.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/NeoPlasmaNetScene.h"

namespace KeyCardNetTest
{
	using FNetScene = NeoPlasmaNetTest::FNetScene;
	using EState = ELevelKeyCardState;

	ALevelKeyCard* CardIn(const UWorld* World)
	{
		const TActorIterator<ALevelKeyCard> It(World);
		return It ? *It : nullptr;
	}

	AEnemyCharacter* BossIn(const UWorld* World)
	{
		const TActorIterator<AEnemyCentaur> It(World);
		return It ? *It : nullptr;
	}

	/** EX-17 without his AI before the client's player, with the card. */
	bool SpawnBoss(FNetScene& Scene)
	{
		const APawn* Player = Scene.FindCarrier();
		UClass* Class = CentaurTest::LoadBossClass();
		if (!Player || !Class)
		{
			return false;
		}
		const FVector Floor = Player->GetActorLocation() - Player->GetSimpleCollisionHalfHeight() * FVector::UpVector;
		const FVector Place = Floor + 700.0 * Player->GetActorForwardVector();
		const FTransform Transform(Player->GetActorRotation() + FRotator(0.0, 180.0, 0.0), Place + Class->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() * FVector::UpVector);
		AEnemyCharacter* Boss = FNetScene::Server()->SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Boss->AutoPossessAI = EAutoPossessAI::Disabled;
		Boss->FinishSpawning(Transform);
		return KeyCardTest::Hang(*Boss, KeyCardTest::MakeArena(Floor, FVector::ZeroVector)) != nullptr;
	}

	/** World shows it in State; on the boss: on his mount and seen once he is there; else where the server has it. */
	bool Sees(FNetScene& Scene, const UWorld* World, const EState State)
	{
		const ALevelKeyCard* Card = CardIn(World);
		const ALevelKeyCard* Original = CardIn(FNetScene::Server());
		if (!Card || !Original)
		{
			Scene.Missing = World->GetName() + TEXT(": no card");
			return false;
		}
		const AEnemyCharacter* Boss = BossIn(World);
		const UKeyCardMountComponent* Mount = Boss ? Boss->FindComponentByClass<UKeyCardMountComponent>() : nullptr;
		const bool bPlace = State == EState::OnBoss
			? Mount && Card->GetActorTransform().Equals(Mount->GetComponentTransform(), 1.0)
			: !Card->GetAttachParentActor() && (State == EState::Falling || Card->GetActorTransform().Equals(Original->GetActorTransform(), 1.0));
		const bool bSeen = Card->IsHidden() == (State == EState::Taken);
		const bool bReach = Card->FindComponentByClass<USphereComponent>()->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		const bool bPowers = Card->GetStates()->IsPowering() == (State == EState::Taken);
		Scene.Missing = FString::Printf(TEXT("%s: state %d, in its place %d (%s), seen right %d, in reach %d, powers right %d"), *World->GetName(), int32(Card->GetCardState()), bPlace,
			*Card->GetActorLocation().ToCompactString(), bSeen, bReach, bPowers);
		return Card->GetCardState() == State && bPlace && bSeen && bReach == (State == EState::Lying) && bPowers;
	}

	void AddAllSee(FAutomationTestBase* Test, const TSharedRef<FNetScene>& Scene, const FString& What, const double Timeout, const EState State)
	{
		NeoPlasmaNetTest::WaitUntil(Test, Scene, What, Timeout, [Scene, State]()
		{
			return Scene->Everybody([Scene, State](const UWorld* World) { return Sees(*Scene, World, State); });
		});
	}

	void AddJoin(FAutomationTestBase* Test, const TSharedRef<FNetScene>& Scene, const int32 Clients)
	{
		NeoPlasmaNetTest::WaitUntil(Test, Scene, TEXT("One more player joins"), 1.0, []() { GEditor->RequestLateJoin(); return true; });
		NeoPlasmaNetTest::WaitUntil(Test, Scene, TEXT("The new player is in"), 40.0, [Clients]() { return FNetScene::Clients().Num() == Clients; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKeyCardNetTest, "TypicalShooter.KeyCard.Net", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FKeyCardNetTest::RunTest(const FString& Parameters)
{
	using namespace KeyCardNetTest;
	using NeoPlasmaNetTest::WaitUntil;
	const TSharedRef<FNetScene> Scene = NeoPlasmaNetTest::Start(this);
	WaitUntil(this, Scene, TEXT("The boss with the card before the client's player"), 5.0, [Scene]() { return SpawnBoss(*Scene); });
	AddAllSee(this, Scene, TEXT("All see it on him"), 10.0, EState::OnBoss);
	AddJoin(this, Scene, 2);
	AddAllSee(this, Scene, TEXT("Who joins in the fight sees it on him too"), 10.0, EState::OnBoss);
	WaitUntil(this, Scene, TEXT("He dies"), 1.0, []()
	{
		UHealthComponent* Health = BossIn(FNetScene::Server())->GetHealth();
		Health->Lose(Health->GetMaxHealth());
		return true;
	});
	AddAllSee(this, Scene, TEXT("All see it fall"), 5.0, EState::Falling);
	AddAllSee(this, Scene, TEXT("All see it lie in the same place"), 5.0, EState::Lying);
	AddJoin(this, Scene, 3);
	AddAllSee(this, Scene, TEXT("Who joins then sees it lie there"), 10.0, EState::Lying);
	WaitUntil(this, Scene, TEXT("The client's player at the card, offered it"), 10.0, [Scene]()
	{
		const ALevelKeyCard* Card = CardIn(FNetScene::Server());
		APawn* Player = Scene->FindCarrier();
		if (FVector::Dist2D(Player->GetActorLocation(), Card->GetActorLocation()) > 60.0)
		{
			Player->TeleportTo(Card->GetActorLocation() + (Player->GetSimpleCollisionHalfHeight() + 5.0) * FVector::UpVector, Player->GetActorRotation());
		}
		return Scene->IsOffered<ALevelKeyCard>();
	});
	NeoPlasmaNetTest::PressKey(this, Scene, TEXT("IA_Interact"));
	AddAllSee(this, Scene, TEXT("Taken: gone for all, it powers the exits"), 5.0, EState::Taken);
	AddJoin(this, Scene, 4);
	AddAllSee(this, Scene, TEXT("Who joins after that sees it taken"), 10.0, EState::Taken);
	NeoPlasmaNetTest::Finish(Scene);
	return true;
}

#endif
