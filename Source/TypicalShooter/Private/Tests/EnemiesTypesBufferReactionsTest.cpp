// Tests for what the buffer's body tells every machine (buffer body R6, R7): in a bare world a hit tells where
// the shot flew in the buffer's own space, and the reaction follows its state (link broken, staggered, dead); in Play In
// Editor as a listen server the client's copy is told the same.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/WeakSpots/EnemyWeakSpotComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/BufferBodyListener.h"
#include "Tests/EnemiesTestFixture.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"
#include "UObject/StrongObjectPtr.h"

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
		TStrongObjectPtr<UBufferBodyListener> Client{NewObject<UBufferBodyListener>()};
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Server() { return NetPIETest::FindWorld(NM_ListenServer); }
		static UWorld* ClientWorld() { return NetPIETest::FindWorld(NM_Client); }

		static bool IsReady()
		{
			const APlayerController* Local = Server() && ClientWorld() ? ClientWorld()->GetFirstPlayerController() : nullptr;
			return Local && Local->GetPawn();
		}

		/** Held in the air near the client's player, looking along Y, without its AI. */
		bool Spawn()
		{
			const FVector Near = ClientWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation() + FVector(300.0, 0.0, 50.0);
			Buffer = SpawnBuffer(*Server(), FTransform(FRotator(0.f, 90.f, 0.f), Near));
			Buffer->DetachFromControllerPendingDestroy();
			Buffer->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			return true;
		}

		static UBufferBodyComponent* ClientBody()
		{
			TActorIterator<AEnemyBuffer> It(ClientWorld());
			return It && It->HasActorBegunPlay() ? It->GetBody() : nullptr;
		}

		bool ListenOnClient() const
		{
			UBufferBodyComponent* Body = ClientBody();
			if (Body)
			{
				Client->Listen(*Body);
			}
			return Body != nullptr;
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
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (the client was told %d reactions, %d hits)"), Timeout, *What,
					State->Client->Reactions.Num(), State->Client->Hits.Num()));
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferBodyHitTest, "TypicalShooter.Enemies.Types.BufferBody.HitsAreTold", ShootingTest::Flags)
bool FEnemiesTypesBufferBodyHitTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferReactionsTest;
	const ShootingTest::FWorldFixture F(true);
	const TStrongObjectPtr<UBufferBodyListener> Told(NewObject<UBufferBodyListener>());
	AEnemyBuffer* Buffer = SpawnBuffer(*F.World, FTransform(FRotator(0.f, 90.f, 0.f), FVector(0.0, 0.0, 100.0)));
	Told->Listen(*Buffer->GetBody());
	F.Tick(Frame, Frame);
	EnemiesTest::Hit(Buffer, 5.f); // damage without a hit: a floor zone, a hack
	TestEqual(TEXT("Damage from nowhere tells nothing"), Told->Hits.Num(), 0);
	Shoot(*Buffer, FVector::ForwardVector, 5.f); // it looks along Y: the shot flies to its left
	if (TestEqual(TEXT("One hit told"), Told->Hits.Num(), 1))
	{
		TestTrue(FString::Printf(TEXT("... to its left (%s)"), *Told->Hits[0].ToString()), Told->Hits[0].Equals(FVector::LeftVector, 0.01));
		TestEqual(TEXT("... with its damage"), Told->Damages[0], 5.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferReactionsTest, "TypicalShooter.Enemies.Types.BufferBody.Reactions", ShootingTest::Flags)
bool FEnemiesTypesBufferReactionsTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesTypesBufferReactionsTest;
	const ShootingTest::FWorldFixture F(true);
	EnemiesTest::SpawnFloor(F);
	AEnemyBuffer* Buffer = SpawnBuffer(*F.World, FTransform(FVector(0.0, 0.0, 100.0)));
	EnemiesTest::SpawnEnemy(F, FVector(400.f, 0.f, 0.f));
	const TStrongObjectPtr<UBufferBodyListener> Told(NewObject<UBufferBodyListener>());
	Told->Listen(*Buffer->GetBody());
	const auto Reaction = [Buffer]() { return Buffer->GetBody()->GetReaction(); };
	const auto HoldLink = [Buffer]() { Buffer->GetAbilities()->Use(EnemyTags::Ability_Link, nullptr); }; // what its tree does
	HoldLink();
	F.Tick(0.3f);
	TestTrue(TEXT("Linked: no reaction"), Buffer->GetLinkedAlly() && Reaction() == EBufferBodyReaction::None);

	Buffer->GetEmitter()->NotifyHit(Buffer->GetEmitter()->GetComponentLocation());
	F.Tick(0.1f);
	TestEqual(TEXT("The link broke"), Reaction(), EBufferBodyReaction::LinkBreak);
	EnemiesTest::Hit(Buffer, 0.4f * Buffer->GetHealth()->GetMaxHealth());
	F.Tick(0.1f);
	TestEqual(TEXT("Staggered: stronger than the broken link"), Reaction(), EBufferBodyReaction::Stagger);
	F.Tick(Buffer->GetStagger()->Settings.Duration + Buffer->GetAbilities()->Find(EnemyTags::Ability_Link)->Cooldown + 0.3f);
	HoldLink();
	TestTrue(TEXT("Over, linked again"), Buffer->GetLinkedAlly() && Reaction() == EBufferBodyReaction::None);
	EnemiesTest::Hit(Buffer, 1000.f);
	F.Tick(0.05f);
	TestEqual(TEXT("Dead"), Reaction(), EBufferBodyReaction::Death);
	using EReaction = EBufferBodyReaction;
	const TArray<EReaction> Expected = {EReaction::LinkBreak, EReaction::Stagger, EReaction::LinkBreak, EReaction::None, EReaction::Death};
	TestTrue(TEXT("Told every change once"), Told->Reactions == Expected);
	TestFalse(TEXT("... none of them instant"), Told->Instants.Contains(true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesBufferReplicatesTest, "TypicalShooter.Enemies.Types.BufferBody.Replicates",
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
	WaitUntil(this, State, TEXT("The client has its copy"), 10.0, [State]() { return State->ListenOnClient(); });
	WaitUntil(this, State, TEXT("A heavy shot"), 1.0, [State]()
	{
		Shoot(*State->Buffer, FVector::ForwardVector, 0.4f * State->Buffer->GetHealth()->GetMaxHealth());
		return true;
	});
	WaitUntil(this, State, TEXT("The client is told of the hit, to its left, and of the stagger"), 5.0, [State]()
	{
		return State->Client->Hits.ContainsByPredicate([](const FVector& Hit) { return Hit.Equals(FVector::LeftVector, 0.05); })
			&& State->Client->Reactions.Contains(EBufferBodyReaction::Stagger);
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
