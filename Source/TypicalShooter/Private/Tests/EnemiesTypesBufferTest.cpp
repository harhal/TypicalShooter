// Tests for the buffer (enemy tactics R17, R25): the pure choice of the ally to link (the token holder, else the one
// closest to the target; only visible ones in range), the incoming damage scale of a damage receiver, and in a world the
// beam link halving the ally's damage, broken by cover (with RelinkCooldown), by a hit on the emitter (core) and by the
// buffer's death.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/Types/EnemyBeamComponent.h"
#include "Enemies/Types/EnemyBuffer.h"
#include "Enemies/Types/EnemyBufferLink.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "GameFramework/Character.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/TestEnemies.h"

namespace EnemiesTypesBufferTest
{
	EnemyBufferLink::FCandidate Candidate(const float DistanceToTarget, const bool bToken = false, const bool bReachable = true)
	{
		EnemyBufferLink::FCandidate C;
		C.DistanceToTarget = DistanceToTarget;
		C.bHasToken = bToken;
		C.bReachable = bReachable;
		return C;
	}

	struct FScene
	{
		AEnemyBuffer* Buffer = nullptr;
		ACharacter* Target = nullptr;
		AEnemyCharacter* Near = nullptr; // closer to the target
		AEnemyCharacter* Far = nullptr;

		explicit FScene(const ShootingTest::FWorldFixture& F)
		{
			EnemiesTest::SpawnFloor(F);
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Buffer = F.World->SpawnActor<ATestEnemyBuffer>(FVector(0.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Target = F.World->SpawnActor<ACharacter>(FVector(1500.f, 0.f, 100.f), FRotator::ZeroRotator, Params);
			Far = EnemiesTest::SpawnEnemy(F, FVector(300.f, 300.f, 0.f));
			Near = EnemiesTest::SpawnEnemy(F, FVector(1000.f, -300.f, 0.f));
			F.Tick(0.3f);
		}

		/** Health the enemy loses from a 10 damage hit. */
		static float LossFromHit(AEnemyCharacter* Enemy)
		{
			const float Before = Enemy->GetHealth()->GetHealth();
			EnemiesTest::Hit(Enemy, 10.f);
			return Before - Enemy->GetHealth()->GetHealth();
		}

		bool IsBeamShown() const
		{
			const UStaticMeshComponent* Beam = Buffer->GetBeam()->GetBeamMesh();
			return Beam && Beam->IsVisible();
		}

		AActor* SpawnWallToNear(const ShootingTest::FWorldFixture& F) const
		{
			AActor* Wall = F.World->SpawnActor<AActor>();
			UBoxComponent* Box = NewObject<UBoxComponent>(Wall);
			Box->SetBoxExtent(FVector(20.f, 200.f, 400.f));
			Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Wall->SetRootComponent(Box);
			Box->RegisterComponent();
			Box->SetWorldLocation(FVector(500.f, -150.f, 400.f));
			return Wall;
		}

		void Update(const ShootingTest::FWorldFixture& F, const float Seconds) const
		{
			for (float Time = 0.f; Time < Seconds; Time += 0.1f)
			{
				Buffer->UpdateAttack(Target, false);
				F.Tick(0.1f);
			}
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChooseTest, "TypicalShooter.Enemies.Types.Buffer.Choose", ShootingTest::Flags)
bool FEnemiesTypesBufferChooseTest::RunTest(const FString& Parameters)
{
	using EnemiesTypesBufferTest::Candidate;
	using EnemyBufferLink::Choose;
	TestEqual(TEXT("Nobody: none"), Choose({}), INDEX_NONE);
	TestEqual(TEXT("Closest to the target"), Choose({Candidate(900.f), Candidate(400.f), Candidate(700.f)}), 1);
	TestEqual(TEXT("The token holder first"), Choose({Candidate(900.f, true), Candidate(400.f)}), 0);
	TestEqual(TEXT("Not one it cannot reach"), Choose({Candidate(900.f), Candidate(400.f, true, false)}), 0);
	TestEqual(TEXT("None reachable: none"), Choose({Candidate(400.f, false, false)}), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferScaleTest, "TypicalShooter.Enemies.Types.Buffer.IncomingScale", ShootingTest::Flags)
bool FEnemiesTypesBufferScaleTest::RunTest(const FString& Parameters)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCharacter* Enemy = EnemiesTest::SpawnEnemy(F);
	UGasDamageReceiverComponent* Receiver = Enemy->FindComponentByClass<UGasDamageReceiverComponent>();
	const UObject* SourceA = GetDefault<ATestEnemyBuffer>();
	const UObject* SourceB = GetDefault<ATestEnemy>();
	TestEqual(TEXT("Full damage by default"), EnemiesTypesBufferTest::FScene::LossFromHit(Enemy), 10.f, 0.01f);
	Receiver->SetIncomingScale(SourceA, 0.5f);
	TestEqual(TEXT("Scaled"), Receiver->GetIncomingScale(), 0.5f, 0.001f);
	TestEqual(TEXT("Halved"), EnemiesTypesBufferTest::FScene::LossFromHit(Enemy), 5.f, 0.01f);
	Receiver->SetIncomingScale(SourceB, 0.5f);
	TestEqual(TEXT("Sources multiply"), Receiver->GetIncomingScale(), 0.25f, 0.001f);
	Receiver->ClearIncomingScale(SourceA);
	Receiver->ClearIncomingScale(SourceB);
	TestEqual(TEXT("Cleared"), EnemiesTypesBufferTest::FScene::LossFromHit(Enemy), 10.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferDefaultsTest, "TypicalShooter.Enemies.Types.Buffer.Defaults", ShootingTest::Flags)
bool FEnemiesTypesBufferDefaultsTest::RunTest(const FString& Parameters)
{
	const AEnemyBuffer* Buffer = GetDefault<ATestEnemyBuffer>();
	TestTrue(TEXT("No gun"), Buffer->AttackAbility == nullptr);
	TestTrue(TEXT("Far behind: the cover role only"), Buffer->AllowedRoles.Num() == 1 && Buffer->AllowedRoles[0] == EEnemyRole::Cover);
	TestTrue(TEXT("Prefers cover"), Buffer->CoverUse.Cover == EEnemyCoverUse::Always);
	TestNotNull(TEXT("A telegraph"), Buffer->GetTelegraph());
	TestTrue(TEXT("A link beam"), Buffer->GetBeam() && Buffer->GetBeam()->Kinds.Contains(EEnemyTelegraphKind::Link));
	const UEnemyWeakSpotComponent* Emitter = Buffer->GetEmitter();
	TestTrue(TEXT("Its emitter is a core"), Emitter && Emitter->Kind == EEnemyWeakSpotKind::Core && Emitter != Buffer->GetHeadWeakSpot());
	TestFalse(TEXT("Never asks for the attack token"), Buffer->CanAttack(Buffer));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferLinkTest, "TypicalShooter.Enemies.Types.Buffer.LinksAlly", ShootingTest::Flags)
bool FEnemiesTypesBufferLinkTest::RunTest(const FString& Parameters)
{
	using EnemiesTypesBufferTest::FScene;
	const ShootingTest::FWorldFixture F(true);
	const FScene S(F);
	S.Update(F, 0.5f);
	TestTrue(TEXT("Linked with the ally closest to the player"), S.Buffer->GetLinkedAlly() == S.Near);
	TestTrue(TEXT("Telegraphed link"), S.Buffer->GetTelegraph()->GetKind() == EEnemyTelegraphKind::Link
		&& S.Buffer->GetTelegraph()->GetTelegraph().Target == S.Near);
	TestTrue(TEXT("A beam to it"), S.IsBeamShown());
	TestEqual(TEXT("The linked ally takes half"), FScene::LossFromHit(S.Near), 5.f, 0.01f);
	TestEqual(TEXT("The other one takes it all"), FScene::LossFromHit(S.Far), 10.f, 0.01f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferBreakTest, "TypicalShooter.Enemies.Types.Buffer.Breaks", ShootingTest::Flags)
bool FEnemiesTypesBufferBreakTest::RunTest(const FString& Parameters)
{
	using EnemiesTypesBufferTest::FScene;
	{
		const ShootingTest::FWorldFixture F(true);
		const FScene S(F);
		S.Update(F, 0.5f);
		AActor* Wall = S.SpawnWallToNear(F);
		S.Update(F, 0.3f);
		TestFalse(TEXT("Cover between: no link to it"), S.Buffer->GetLinkedAlly() == S.Near);
		TestEqual(TEXT("Full damage again"), FScene::LossFromHit(S.Near), 10.f, 0.01f);
		TestNull(TEXT("No new link before RelinkCooldown"), S.Buffer->GetLinkedAlly());
		Wall->Destroy();
		S.Update(F, S.Buffer->RelinkCooldown * 0.5f);
		TestNull(TEXT("Still cooling down"), S.Buffer->GetLinkedAlly());
		S.Update(F, S.Buffer->RelinkCooldown * 0.5f + 0.3f);
		TestTrue(TEXT("Linked again"), S.Buffer->GetLinkedAlly() == S.Near);
	}
	{
		const ShootingTest::FWorldFixture F(true);
		const FScene S(F);
		S.Update(F, 0.5f);
		S.Buffer->GetEmitter()->NotifyHit(S.Buffer->GetEmitter()->GetComponentLocation());
		TestNull(TEXT("Emitter hit: unlinked"), S.Buffer->GetLinkedAlly());
		TestEqual(TEXT("Full damage"), FScene::LossFromHit(S.Near), 10.f, 0.01f);
		S.Update(F, 0.3f);
		TestNull(TEXT("Cooling down"), S.Buffer->GetLinkedAlly());
	}
	const ShootingTest::FWorldFixture F(true);
	const FScene S(F);
	S.Update(F, 0.5f);
	EnemiesTest::Hit(S.Buffer, S.Buffer->GetHealth()->GetMaxHealth() * 2.f);
	F.Tick(0.05f);
	TestEqual(TEXT("Buffer dead: full damage"), FScene::LossFromHit(S.Near), 10.f, 0.01f);
	return true;
}

#endif
