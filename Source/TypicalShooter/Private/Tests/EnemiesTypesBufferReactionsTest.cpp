// Tests for what the buffer's body tells every machine (buffer body R6, R7): in a bare world a hit leans the chair along
// the shot whichever way the buffer faces, and the reaction follows its state (link broken, staggered, dead); in Play In
// Editor as a listen server the client's copy rocks the same way and learns of the stagger and its end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/BufferBodyComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"

namespace EnemiesTypesBufferReactionsTest
{
	constexpr float Frame = 1.f / 60.f;

	/** A shot flying along Direction. */
	void Shoot(AEnemyBuffer& Buffer, const FVector& Direction, const float Amount)
	{
		FShotDamage Damage;
		Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Amount);
		FHitResult Hit(&Buffer, nullptr, Buffer.GetActorLocation(), -Direction);
		Hit.TraceStart = Buffer.GetActorLocation() - 100.0 * Direction;
		Hit.TraceEnd = Buffer.GetActorLocation() + 100.0 * Direction;
		IShotDamageReceiver::FindOnActor(&Buffer)->ReceiveShotDamage(Damage, Hit);
	}

	AEnemyBuffer* SpawnBuffer(UWorld& World, const FTransform& Transform)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World.SpawnActor<ATestEnemyBuffer>(ATestEnemyBuffer::StaticClass(), Transform, Params);
	}

	struct FNetState
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<AEnemyBuffer> Buffer;
		FVector2D ClientLean = FVector2D::ZeroVector;
		bool bClientSawStagger = false;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Server() { return NetPIETest::FindWorld(NM_ListenServer); }
		static UWorld* Client() { return NetPIETest::FindWorld(NM_Client); }

		static bool IsReady()
		{
			const APlayerController* Local = Server() && Client() ? Client()->GetFirstPlayerController() : nullptr;
			return Local && Local->GetPawn();
		}

		/** Held in the air near the client's player, looking along Y, without its AI. */
		bool Spawn()
		{
			const FVector Near = Client()->GetFirstPlayerController()->GetPawn()->GetActorLocation() + FVector(300.0, 0.0, 50.0);
			Buffer = SpawnBuffer(*Server(), FTransform(FRotator(0.f, 90.f, 0.f), Near));
			Buffer->DetachFromControllerPendingDestroy();
			Buffer->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			return true;
		}

		static UBufferBodyComponent* ClientBody()
		{
			TActorIterator<AEnemyBuffer> It(Client());
			return It && It->HasActorBegunPlay() ? It->GetBody() : nullptr;
		}

		void Watch()
		{
			if (const UBufferBodyComponent* Body = ClientBody())
			{
				const FVector2D Lean = Body->GetChair().GetTilt();
				ClientLean = Lean.Size() > ClientLean.Size() ? Lean : ClientLean;
				bClientSawStagger |= Body->GetReaction() == EBufferBodyReaction::Stagger;
			}
		}
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FNetState>& State, const FString& What, const double Timeout,
		TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, State, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			State->StepStarted = State->StepStarted == 0.0 ? Now : State->StepStarted;
			const bool bDone = !State->bFailed && Condition();
			if (!bDone && !State->bFailed && Now - State->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (the client leaned by %s)"), Timeout, *What,
					*State->ClientLean.ToString()));
				State->bFailed = true;
			}
			if (bDone || State->bFailed)
			{
				State->StepStarted = 0.0;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferChairHitTest, "TypicalShooter.Enemies.Types.BufferChair.HitsRockIt", ShootingTest::Flags)
bool FEnemiesTypesBufferChairHitTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferReactionsTest;
	const ShootingTest::FWorldFixture F(true);
	AEnemyBuffer* Buffer = SpawnBuffer(*F.World, FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.0, 0.0, 100.0)));
	F.Tick(Frame, Frame);
	Shoot(*Buffer, FVector::ForwardVector, 5.f); // it looks along Y: the shot flies to its left
	F.Tick(3.f * Frame, Frame);
	const FVector2D Lean = Buffer->GetBody()->GetChair().GetTilt();
	TestTrue(FString::Printf(TEXT("Leans along the shot, to its left (%s)"), *Lean.ToString()), Lean.Y < -0.3 && FMath::Abs(Lean.X) < 0.05);

	AEnemyBuffer* Other = SpawnBuffer(*F.World, FTransform(FVector(500.0, 0.0, 100.0)));
	F.Tick(Frame, Frame);
	EnemiesTest::Hit(Other, 5.f); // damage without a hit: a floor zone, a hack
	F.Tick(3.f * Frame, Frame);
	TestTrue(TEXT("Damage from nowhere does not rock it"), Other->GetBody()->GetChair().GetTilt().IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferReactionsTest, "TypicalShooter.Enemies.Types.BufferChair.Reactions", ShootingTest::Flags)
bool FEnemiesTypesBufferReactionsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferReactionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyBuffer* Buffer = SpawnBuffer(*F.World, FTransform(FVector(0.0, 0.0, 100.0)));
	EnemiesTest::SpawnEnemy(F, FVector(400.f, 0.f, 0.f));
	const auto Reaction = [Buffer]() { return Buffer->GetBody()->GetReaction(); };
	F.Tick(0.3f);
	TestTrue(TEXT("Linked: no reaction"), Buffer->GetLinkedAlly() && Reaction() == EBufferBodyReaction::None);

	Buffer->GetEmitter()->NotifyHit(Buffer->GetEmitter()->GetComponentLocation());
	F.Tick(0.1f);
	TestEqual(TEXT("The link broke"), Reaction(), EBufferBodyReaction::LinkBreak);
	EnemiesTest::Hit(Buffer, 0.4f * Buffer->GetHealth()->GetMaxHealth());
	F.Tick(0.1f);
	TestEqual(TEXT("Staggered: stronger than the broken link"), Reaction(), EBufferBodyReaction::Stagger);
	F.Tick(Buffer->GetStagger()->Settings.Duration + Buffer->RelinkCooldown + 0.3f);
	TestEqual(TEXT("Over, linked again"), Reaction(), EBufferBodyReaction::None);
	EnemiesTest::Hit(Buffer, 1000.f);
	F.Tick(0.05f);
	TestEqual(TEXT("Dead"), Reaction(), EBufferBodyReaction::Death);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferReplicatesTest, "TypicalShooter.Enemies.Types.BufferChair.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesTypesBufferReplicatesTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferReactionsTest;
	const TSharedRef<FNetState> State = MakeShared<FNetState>();
	State->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, State, TEXT("A listen server with a client"), 30.0, []() { return FNetState::IsReady(); });
	WaitUntil(this, State, TEXT("A buffer near the client's player"), 1.0, [State]() { return State->Spawn(); });
	WaitUntil(this, State, TEXT("The client has its copy"), 10.0, []() { return FNetState::ClientBody() != nullptr; });
	WaitUntil(this, State, TEXT("A heavy shot"), 1.0, [State]()
	{
		Shoot(*State->Buffer, FVector::ForwardVector, 0.4f * State->Buffer->GetHealth()->GetMaxHealth());
		return true;
	});
	WaitUntil(this, State, TEXT("The client's chair leans along the shot, the client sees the stagger"), 5.0, [State]()
	{
		State->Watch();
		return State->ClientLean.Y < -1.0 && FMath::Abs(State->ClientLean.X) < 0.1 && State->bClientSawStagger;
	});
	WaitUntil(this, State, TEXT("... and its end"), 5.0, []()
	{
		const UBufferBodyComponent* Body = FNetState::ClientBody();
		return Body && Body->GetReaction() != EBufferBodyReaction::Stagger;
	});
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([State]()
	{
		State->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
