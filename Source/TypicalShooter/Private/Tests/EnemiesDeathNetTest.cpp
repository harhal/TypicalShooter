// Death over the network (DeathEffects R11), Play In Editor on Lvl_TestSandbox as a listen server with a client: everybody sees the
// robot in parts, then its pile, and the pile grow; a player who joins later finds it already in parts, does not see it fall, and finds the pile.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/CapsuleComponent.h"
#include "Enemies/EnemyDeathComponent.h"
#include "EngineUtils.h"
#include "Scrap/ScrapPile.h"
#include "Tests/EnemiesDeathPartsLook.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/NeoPlasmaNetScene.h"
#include "Tests/ScrapTestFixture.h"
#include "Tests/TestBodyDownListener.h"
#include "UObject/StrongObjectPtr.h"

namespace EnemiesDeathNetTest
{
	using FNetScene = NeoPlasmaNetTest::FNetScene;

	/** The rifleman without its AI, Side cm aside of the place before the client's player; its body stays for LifeSpan if that is set. */
	AEnemyCharacter* Spawn(FNetScene& Scene, const double Side, const float LifeSpan = 0.f)
	{
		UClass* Class = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer);
		const APawn* Player = Scene.FindCarrier();
		if (!Class || !Player)
		{
			return nullptr;
		}
		const double Lift = Class->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() - Player->GetSimpleCollisionHalfHeight();
		const FTransform Transform(Player->GetActorLocation() + 300.0 * Player->GetActorForwardVector() + Side * Player->GetActorRightVector() + Lift * FVector::UpVector);
		AEnemyCharacter* Robot = FNetScene::Server()->SpawnActorDeferred<AEnemyCharacter>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Robot->AutoPossessAI = EAutoPossessAI::Disabled;
		Robot->FinishSpawning(Transform);
		Robot->DeathLifeSpan = LifeSpan > 0.f ? LifeSpan : Robot->DeathLifeSpan;
		return Robot;
	}

	int32 CountRobots(const UWorld* World)
	{
		int32 Found = 0;
		for (TActorIterator<AEnemyCharacter> It(World); It; ++It)
		{
			Found += It->HasActorBegunPlay() ? 1 : 0;
		}
		return Found;
	}

	/** World's only robot is dead, in parts, and nobody runs into it. */
	bool SeesItInParts(FNetScene& Scene, const UWorld* World)
	{
		const TActorIterator<AEnemyCharacter> It(World);
		if (!It)
		{
			Scene.Missing = FString::Printf(TEXT("%s: no body"), *World->GetName());
			return false;
		}
		const bool bParts = !It->GetMesh()->IsVisible() && EnemiesDeathPartsTest::ShowsParts(**It);
		const bool bFree = It->GetCapsuleComponent()->GetCollisionEnabled() == ECollisionEnabled::NoCollision;
		Scene.Missing = FString::Printf(TEXT("%s: dead %d, down %d, in parts %d, no collision %d"), *World->GetName(), It->IsDead(), It->GetDeath()->IsDown(), bParts, bFree);
		return It->IsDead() && It->GetDeath()->IsDown() && bParts && bFree;
	}

	/** World has one pile with Amount in it, in the same place as the server's, and as many pieces of it are seen. */
	bool SeesThePile(FNetScene& Scene, const UWorld* World, const float Amount)
	{
		const TActorIterator<AScrapPile> Original(FNetScene::Server());
		TActorIterator<AScrapPile> Copy(World);
		if (!Original || !Copy)
		{
			Scene.Missing = FString::Printf(TEXT("%s: pile %d, on the server %d"), *World->GetName(), bool(Copy), bool(Original));
			return false;
		}
		const int32 Pieces = ScrapTest::SeenPieces(**Copy).Num();
		const bool bSame = FMath::IsNearlyEqual(Copy->GetAmount(), Amount, 0.01f) && Pieces == Copy->GetPieces()->Shape->CountPieces(Amount);
		const bool bThere = Copy->GetActorLocation().Equals(Original->GetActorLocation(), 1.0) && Copy->GetActorRotation().Equals(Original->GetActorRotation(), 1.0);
		const float Held = Copy->GetAmount();
		++Copy;
		const bool bOne = !Copy;
		Scene.Missing = FString::Printf(TEXT("%s: holds %.2f of %.2f in %d pieces, in its place %d, only one %d"), *World->GetName(), Held, Amount, Pieces, bThere, bOne);
		return bSame && bThere && bOne;
	}

	/** The scrap of one robot of Spawn. */
	float ScrapOfOne()
	{
		return EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Enforcer)->GetDefaultObject<AEnemyCharacter>()->GetDeath()->Scrap;
	}

	/** Listens to every body that comes to a client which has no player yet. */
	struct FJoiner
	{
		TStrongObjectPtr<UTestBodyDownListener> Heard{NewObject<UTestBodyDownListener>()};
		TSet<TWeakObjectPtr<UWorld>> Known;

		void KnowPresent()
		{
			ForNewWorlds([](UWorld&) {});
		}

		void Listen()
		{
			ForNewWorlds([this](UWorld& World)
			{
				World.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateWeakLambda(Heard.Get(), [Listener = Heard.Get()](AActor* Actor)
				{
					if (AEnemyCharacter* Body = Cast<AEnemyCharacter>(Actor))
					{
						Body->GetDeath()->OnDown.AddUniqueDynamic(Listener, &UTestBodyDownListener::HandleDown);
					}
				}));
			});
		}

	private:
		void ForNewWorlds(const TFunctionRef<void(UWorld&)> Do)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.WorldType == EWorldType::PIE ? Context.World() : nullptr;
				if (World && !Known.Contains(World))
				{
					Known.Add(World);
					Do(*World);
				}
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathPileNetTest, "TypicalShooter.Enemies.Death.PileReplicates", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesDeathPileNetTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<TWeakObjectPtr<AEnemyCharacter>> Robot = MakeShared<TWeakObjectPtr<AEnemyCharacter>>();
	WaitUntil(this, Scene, TEXT("A robot before the client's player"), 5.0, [Scene, Robot]()
	{
		*Robot = EnemiesDeathNetTest::Spawn(*Scene, 0.0);
		return Robot->IsValid();
	});
	WaitUntil(this, Scene, TEXT("Both see it"), 10.0, [Scene]() { return Scene->Everybody([](const UWorld* World) { return EnemiesDeathNetTest::CountRobots(World) == 1; }); });
	WaitUntil(this, Scene, TEXT("It is killed"), 1.0, [Robot]() { EnemiesTest::Hit(Robot->Get(), 100000.f); return (*Robot)->IsDead(); });
	WaitUntil(this, Scene, TEXT("The client sees it in parts"), 5.0, [Scene]() { return EnemiesDeathNetTest::SeesItInParts(*Scene, FNetScene::Clients()[0]); });
	WaitUntil(this, Scene, TEXT("Both see the pile"), 10.0, [Scene]()
	{
		return Scene->Everybody([Scene](const UWorld* World) { return EnemiesDeathNetTest::SeesThePile(*Scene, World, EnemiesDeathNetTest::ScrapOfOne()); });
	});
	WaitUntil(this, Scene, TEXT("The body is gone for both"), 5.0, [Scene]() { return Scene->Everybody([](const UWorld* World) { return EnemiesDeathNetTest::CountRobots(World) == 0; }); });
	WaitUntil(this, Scene, TEXT("Another one dies close by"), 1.0, [Scene]()
	{
		AEnemyCharacter* Second = EnemiesDeathNetTest::Spawn(*Scene, 80.0);
		EnemiesTest::Hit(Second, 100000.f);
		return Second->IsDead();
	});
	WaitUntil(this, Scene, TEXT("Both see the same pile grow"), 10.0, [Scene]()
	{
		return Scene->Everybody([Scene](const UWorld* World) { return EnemiesDeathNetTest::SeesThePile(*Scene, World, 2.f * EnemiesDeathNetTest::ScrapOfOne()); });
	});
	Finish(Scene);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesDeathLateJoinerTest, "TypicalShooter.Enemies.Death.LateJoinerSeesItDone", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesDeathLateJoinerTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	using EnemiesDeathNetTest::FJoiner;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<FJoiner> Joiner = MakeShared<FJoiner>();
	WaitUntil(this, Scene, TEXT("Two robots die and leave one pile, the body of a third stays"), 5.0, [Scene]()
	{
		for (AEnemyCharacter* Robot : {EnemiesDeathNetTest::Spawn(*Scene, -150.0), EnemiesDeathNetTest::Spawn(*Scene, -70.0), EnemiesDeathNetTest::Spawn(*Scene, 150.0, 120.f)})
		{
			if (!Robot)
			{
				return false;
			}
			EnemiesTest::Hit(Robot, 100000.f);
		}
		return true;
	});
	const TFunction<bool()> AllSeeBoth = [Scene]()
	{
		return Scene->Everybody([Scene](const UWorld* World)
		{
			return EnemiesDeathNetTest::CountRobots(World) == 1 && EnemiesDeathNetTest::SeesItInParts(*Scene, World) && EnemiesDeathNetTest::SeesThePile(*Scene, World, 2.f * EnemiesDeathNetTest::ScrapOfOne());
		});
	};
	WaitUntil(this, Scene, TEXT("Both see the pile and the body"), 10.0, AllSeeBoth);
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, [Joiner]()
	{
		Joiner->KnowPresent();
		GEditor->RequestLateJoin();
		return true;
	});
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, [Joiner]()
	{
		Joiner->Listen();
		return FNetScene::Clients().Num() == 2;
	});
	WaitUntil(this, Scene, TEXT("All three see the pile and the body"), 10.0, AllSeeBoth);
	WaitUntil(this, Scene, TEXT("The joined one was told that it has been down for long"), 1.0, [this, Joiner]()
	{
		TestEqual(TEXT("Down for long"), Joiner->Heard->Done, 1);
		TestEqual(TEXT("Just came down"), Joiner->Heard->JustNow, 0);
		return true;
	});
	Finish(Scene);
	return true;
}

#endif
