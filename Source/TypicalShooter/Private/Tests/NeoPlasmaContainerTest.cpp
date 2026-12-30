// Tests of the NeoPlasma container of a level as authored (NeoPlasma R14-R16): its cores are taken and put in by hand, it goes off
// whole and only from shots, an empty one does nothing.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Carry/HandsComponent.h"
#include "InteractionComponent.h"
#include "NeoPlasma/NeoPlasmaContainer.h"
#include "Tests/NeoPlasmaTestFixture.h"

namespace NeoPlasmaContainerTest
{
	/** The player before a container with so many cores in it. */
	struct FScene
	{
		ShootingTest::FWorldFixture F{true};
		ANeoPlasmaContainer* Container = nullptr;
		ACharacter* Player = nullptr;
		UHandsComponent* Hands = nullptr;

		explicit FScene(const int32 Cores)
		{
			EnemiesTest::SpawnFloor(F);
			UClass* PlayerClass = LoadClass<ACharacter>(nullptr, TEXT("/Game/Characters/Blueprints/Common/Common/Common/BP_FirstPersonCharacter.BP_FirstPersonCharacter_C"));
			Player = F.World->SpawnActor<ACharacter>(PlayerClass, FTransform(FVector(0.0, 0.0, 100.0)));
			Player->SpawnDefaultController();
			Hands = UHandsComponent::Find(Player);
			Container = NeoPlasmaTest::SpawnContainer(*F.World, FTransform(FRotator(0.0, 90.0, 0.0), FVector(130.0, 0.0, 0.0)), Cores);
			F.Tick(0.3f);
		}

		bool IsReady(FAutomationTestBase& Test) const { return Test.TestTrue(TEXT("A container before the player"), Container && Hands); }

		bool IsOffered(const AActor* Actor) const
		{
			F.Tick(0.2f);
			return Player->FindComponentByClass<UInteractionComponent>()->GetCandidates().Contains(const_cast<AActor*>(Actor));
		}

		/** The action shown for the container. */
		bool Says(const EInteractionType Action) const
		{
			return UInteractionComponent::GetCandidateLabel(Container, Player).ToString().StartsWith(UInteractionComponent::GetActionLabel(Action).ToString());
		}

		int32 CountSeenCores() const
		{
			const UStaticMesh* Ball = NeoPlasmaTest::LoadCoreClass().GetDefaultObject()->GetBall()->GetStaticMesh();
			TInlineComponentArray<UStaticMeshComponent*> Meshes(Container);
			return Meshes.FilterByPredicate([Ball](const UStaticMeshComponent* Mesh) { return Mesh->GetStaticMesh() == Ball && Mesh->IsVisible(); }).Num();
		}

		bool IsSeen() const
		{
			TInlineComponentArray<UStaticMeshComponent*> Meshes(Container);
			return Meshes.ContainsByPredicate([](const UStaticMeshComponent* Mesh) { return Mesh->IsVisible(); });
		}

		/** A shot from the player's side; whether it struck the container. */
		bool Shoot(const float Amount) const
		{
			FHitResult Hit;
			const FVector Middle = Container->GetComponentsBoundingBox().GetCenter();
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(Player);
			if (!F.World->LineTraceSingleByChannel(Hit, Middle - FVector(120.0, 0.0, 0.0), Middle, ECC_GameTraceChannel1, Params) || Hit.GetActor() != Container)
			{
				return false;
			}
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
			IShotDamageReceiver::FindOnActor(Container)->ReceiveShotDamage(Damage, Hit);
			F.Tick(0.1f);
			return true;
		}

		int32 CountPools() const { return NeoPlasmaTest::FindAll<AEnemyPlasmaPool>(F).Num(); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaContainerHandsTest, "TypicalShooter.NeoPlasma.Container.TakenAndPutIn", ShootingTest::Flags)
bool FNeoPlasmaContainerHandsTest::RunTest(const FString& Parameters)
{
	const NeoPlasmaContainerTest::FScene S(1);
	if (!S.IsReady(*this))
	{
		return false;
	}
	TestTrue(TEXT("As many as set for it"), S.Container->GetCoresLeft() == 1 && S.CountSeenCores() == 1);
	TestTrue(TEXT("Offered to empty hands"), S.IsOffered(S.Container) && S.Says(EInteractionType::PickUp));
	UHandsComponent::UseOn(S.Player, S.Container);
	const TWeakObjectPtr<AActor> First = S.Hands->GetCarried();
	TestTrue(TEXT("A core straight into the hands"), First.IsValid() && First->IsA<ANeoPlasmaCore>());
	TestTrue(TEXT("... out of it"), S.Container->GetCoresLeft() == 0 && S.CountSeenCores() == 0);

	ANeoPlasmaCore* Second = NeoPlasmaTest::Drop(S.F, FVector(0.0, 90.0, 0.0));
	TestTrue(TEXT("Full hands are offered a free place"), S.IsOffered(S.Container) && S.Says(EInteractionType::PutIn));
	TestFalse(TEXT("... and nothing else"), S.IsOffered(Second));
	UHandsComponent::UseOn(S.Player, S.Container);
	TestTrue(TEXT("Put back"), !S.Hands->IsFull() && !First.IsValid() && S.Container->GetCoresLeft() == 1);
	TestTrue(TEXT("A second one"), S.Hands->Take(Second));
	UHandsComponent::UseOn(S.Player, S.Container);
	TestTrue(TEXT("Both places are taken"), S.Container->GetCoresLeft() == 2 && S.CountSeenCores() == 2);

	ANeoPlasmaCore* Third = NeoPlasmaTest::Drop(S.F, FVector(0.0, 90.0, 0.0));
	TestTrue(TEXT("A third one"), S.Hands->Take(Third));
	TestFalse(TEXT("No place for it"), S.IsOffered(S.Container));
	UHandsComponent::UseOn(S.Player, S.Container);
	TestTrue(TEXT("It stays in the hands"), S.Hands->GetCarried() == Third && S.Container->GetCoresLeft() == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaContainerBlastTest, "TypicalShooter.NeoPlasma.Container.GoesOffWhole", ShootingTest::Flags)
bool FNeoPlasmaContainerBlastTest::RunTest(const FString& Parameters)
{
	const NeoPlasmaContainerTest::FScene S(2);
	if (!S.IsReady(*this))
	{
		return false;
	}
	ANeoPlasmaCore* Near = NeoPlasmaTest::Drop(S.F, FVector(230.0, 0.0, 0.0));
	NeoPlasmaTest::Shoot(*Near);
	S.F.Tick(0.5f);
	TestEqual(TEXT("A blast beside it does nothing"), S.Container->GetCoresLeft(), 2);
	const int32 PoolsBefore = S.CountPools();

	const USimpleDamageReceiverComponent* Victim = NeoPlasmaTest::SpawnVictim(S.F, FVector(130.0, 250.0, 0.0));
	TestTrue(TEXT("A shot strikes it"), S.Shoot(S.Container->Durability * 0.5f));
	TestEqual(TEXT("One is not enough"), S.Container->GetCoresLeft(), 2);
	S.Shoot(S.Container->Durability);
	TestTrue(TEXT("It goes off with everything in it"), S.Container->GetCoresLeft() == 0 && S.CountSeenCores() == 0);
	TestTrue(TEXT("... hurts who stands near"), NeoPlasmaTest::Lost(*Victim) > 0.f);
	TestEqual(TEXT("... and leaves one pool"), S.CountPools(), PoolsBefore + 1);
	TestTrue(TEXT("The frame is left"), S.IsSeen());
	S.Hands->Take(NeoPlasmaTest::Drop(S.F, FVector(0.0, 90.0, 0.0)));
	TestFalse(TEXT("... of no use to anybody"), S.IsOffered(S.Container));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FNeoPlasmaContainerEmptyTest, "TypicalShooter.NeoPlasma.Container.EmptyIsHarmless", ShootingTest::Flags)
bool FNeoPlasmaContainerEmptyTest::RunTest(const FString& Parameters)
{
	const NeoPlasmaContainerTest::FScene S(0);
	if (!S.IsReady(*this))
	{
		return false;
	}
	TestFalse(TEXT("Nothing to take"), S.IsOffered(S.Container));
	TestTrue(TEXT("A shot strikes it"), S.Shoot(S.Container->Durability * 2.f));
	TestEqual(TEXT("A shot does not set it off"), S.CountPools(), 0);
	S.Hands->Take(NeoPlasmaTest::Drop(S.F, FVector(0.0, 90.0, 0.0)));
	UHandsComponent::UseOn(S.Player, S.Container);
	TestEqual(TEXT("It is still of use"), S.Container->GetCoresLeft(), 1);
	S.F.Tick(0.1f);
	TestTrue(TEXT("A shot strikes it again"), S.Shoot(S.Container->Durability * 0.5f));
	TestEqual(TEXT("The earlier ones do not count"), S.Container->GetCoresLeft(), 1);
	return true;
}

#endif
