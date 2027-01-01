// The end of the centaur boss over the network (Docs/Features/DeathEffects.md R9, R11), Play In Editor on Lvl_TestSandbox as a listen
// server with a client: who joins after it sees the heaps and the containers, not the body and not the fall.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "EngineUtils.h"
#include "Scrap/ScrapPile.h"
#include "Tests/EnemiesCentaurDeathFixture.h"
#include "Tests/NeoPlasmaNetScene.h"

namespace EnemiesCentaurDeathNetTest
{
	using FNetScene = NeoPlasmaNetTest::FNetScene;

	AEnemyCentaur* Spawn(FNetScene& Scene)
	{
		UClass* Class = CentaurTest::LoadBossClass();
		const APawn* Player = Scene.FindCarrier();
		if (!Class || !Player)
		{
			return nullptr;
		}
		const double Lift = Class->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() - Player->GetSimpleCollisionHalfHeight();
		const FTransform Transform(Player->GetActorLocation() + 500.0 * Player->GetActorForwardVector() + Lift * FVector::UpVector);
		AEnemyCentaur* Boss = FNetScene::Server()->SpawnActorDeferred<AEnemyCentaur>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		Boss->AutoPossessAI = EAutoPossessAI::Disabled;
		Boss->FinishSpawning(Transform);
		return Boss;
	}

	AEnemyCentaur* Find(const UWorld* World)
	{
		const TActorIterator<AEnemyCentaur> It(World);
		return It ? *It : nullptr;
	}

	/** World has the heaps, no body, and the containers where the server has them. */
	bool SeesItDone(FNetScene& Scene, const UWorld* World)
	{
		const AEnemyCentaur* Original = Find(FNetScene::Server());
		const AEnemyCentaur* Copy = Find(World);
		if (!Original || !Copy || !Copy->HasActorBegunPlay())
		{
			Scene.Missing = FString::Printf(TEXT("%s: no boss"), *World->GetName());
			return false;
		}
		int32 Piles = 0;
		for (TActorIterator<AScrapPile> It(World); It; ++It)
		{
			Piles += It->GetAmount() > 0.f ? 1 : 0;
		}
		double Off = 0.0;
		int32 Seen = MAX_int32;
		for (const UEnemyTankComponent* Tank : CentaurDeathTest::Tanks(*Copy))
		{
			const UEnemyTankComponent* Same = FindObjectFast<UEnemyTankComponent>(const_cast<AEnemyCentaur*>(Original), Tank->GetFName());
			Off = FMath::Max(Off, FVector::Dist(Tank->GetComponentLocation(), Same->GetComponentLocation()));
			Seen = FMath::Min(Seen, CentaurDeathTest::CountSeen(*Tank));
		}
		const bool bGone = CentaurDeathTest::IsBodyGone(*Copy);
		Scene.Missing = FString::Printf(TEXT("%s: %d heaps, body gone %d, containers %.1f cm off, meshes of one seen %d, body plays %s"), *World->GetName(), Piles, bGone, Off, Seen,
			*GetNameSafe(Copy->GetMesh()->GetAnimInstance()->GetCurrentActiveMontage()));
		return Copy->GetDeath()->AreRemainsLeft() && Piles >= 1 && bGone && Off < 5.0 && Seen >= 4;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurDeathLateJoinerTest, "TypicalShooter.Enemies.Centaur.Death.LateJoinerSeesItDone", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesCentaurDeathLateJoinerTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<TWeakObjectPtr<AEnemyCentaur>> Boss = MakeShared<TWeakObjectPtr<AEnemyCentaur>>();
	WaitUntil(this, Scene, TEXT("The boss before the client's player"), 5.0, [Scene, Boss]()
	{
		*Boss = EnemiesCentaurDeathNetTest::Spawn(*Scene);
		return Boss->IsValid();
	});
	WaitUntil(this, Scene, TEXT("Both see it"), 10.0, [Scene]()
	{
		return Scene->Everybody([](const UWorld* World) { const AEnemyCentaur* Copy = EnemiesCentaurDeathNetTest::Find(World); return Copy && Copy->HasActorBegunPlay(); });
	});
	WaitUntil(this, Scene, TEXT("It is beaten"), 1.0, [Boss]()
	{
		(*Boss)->GetHealth()->Lose((*Boss)->GetHealth()->GetMaxHealth());
		return (*Boss)->IsDead();
	});
	const TFunction<bool()> AllSeeItDone = [Scene]()
	{
		return Scene->Everybody([Scene](const UWorld* World) { return EnemiesCentaurDeathNetTest::SeesItDone(*Scene, World); });
	};
	WaitUntil(this, Scene, TEXT("Both see the heaps and the containers"), 15.0, AllSeeItDone);
	WaitUntil(this, Scene, TEXT("A third player joins"), 1.0, []()
	{
		GEditor->RequestLateJoin();
		return true;
	});
	WaitUntil(this, Scene, TEXT("The third player is in"), 40.0, []() { return FNetScene::Clients().Num() == 2; });
	WaitUntil(this, Scene, TEXT("All three see the heaps and the containers"), 10.0, AllSeeItDone);
	Finish(Scene);
	return true;
}

#endif
