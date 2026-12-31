// The centaur over the network (BossCentaur R23, R25) in Play In Editor on Lvl_TestSandbox as a listen server with a client:
// the client sees the slam's sign, bucket and wave, the ram, the storm's circles, the hole of a tank, the phase and the stun. Then a third
// player joins in the middle of it and sees the same state; the boss dead, no rocket is left for anybody, and a fourth player finds
// its body with what is left in the tanks (NeoPlasma R8, R13).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Editor.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyRamAbility.h"
#include "Enemies/Abilities/EnemyRocketsAbility.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyBodyPartComponent.h"
#include "Enemies/EnemyPhasesComponent.h"
#include "Enemies/EnemyTankComponent.h"
#include "Enemies/Tactics/EnemyStaggerComponent.h"
#include "Enemies/Types/EnemyRocket.h"
#include "Enemies/Types/EnemyShockwave.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Particles/ParticleSystemComponent.h"
#include "Shooting/HealthAttributeSet.h"
#include "Shooting/HealthComponent.h"
#include "Tests/AutomationEditorCommon.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/EnemyWavesTestGuard.h"
#include "Tests/NetPIETestSettings.h"
#include "Tests/TestMaps.h"
#include "UI/CombatHud/BossStatusSubsystem.h"

namespace EnemiesCentaurNetTest
{
	/** Longer than the test: the state a joining player has to find. */
	constexpr float Lasting = 120.f;

	template <typename T>
	int32 Count(const UWorld* World)
	{
		int32 Found = 0;
		for (TActorIterator<T> It(World); It; ++It)
		{
			++Found;
		}
		return Found;
	}

	UEnemyTankComponent* GetTank(AEnemyCentaur& Boss) { return FindObjectFast<UEnemyTankComponent>(&Boss, TEXT("TankLeft")); }

	struct FNetFight
	{
		NetPIETest::FPlaySettings Saved;
		TWeakObjectPtr<AEnemyCentaur> Boss;
		/** What the client saw of the slam. */
		bool bSign = false;
		bool bOverhead = false;
		bool bFloor = false;
		bool bWave = false;
		/** ... of the ram. */
		bool bPaws = false;
		bool bGallops = false;
		FVector RamFrom = FVector::ZeroVector;
		FString Missing;
		double StepStarted = 0.0;
		bool bFailed = false;

		static UWorld* Server() { return NetPIETest::FindWorld(NM_ListenServer); }

		/** The clients whose player has a body. */
		static TArray<UWorld*> Clients()
		{
			TArray<UWorld*> Found;
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				UWorld* World = Context.WorldType == EWorldType::PIE ? Context.World() : nullptr;
				const APlayerController* Local = World && World->GetNetMode() == NM_Client ? World->GetFirstPlayerController() : nullptr;
				if (Local && Local->GetPawn())
				{
					Found.Add(World);
				}
			}
			return Found;
		}

		static AEnemyCentaur* CopyIn(const UWorld* World)
		{
			const TActorIterator<AEnemyCentaur> It(World);
			return It && It->HasActorBegunPlay() ? *It : nullptr;
		}

		/** The first client's player on the server. */
		static APawn* Target()
		{
			for (TActorIterator<APlayerController> It(Server()); It; ++It)
			{
				if (!It->IsLocalController() && It->GetPawn())
				{
					return It->GetPawn();
				}
			}
			return nullptr;
		}

		/** In front of the client's player, without its AI; the players outlive everything it does. */
		bool Spawn()
		{
			for (TActorIterator<APlayerController> It(Server()); It; ++It)
			{
				if (UAbilitySystemComponent* Asc = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(It->GetPawn()))
				{
					Asc->SetNumericAttributeBase(UHealthAttributeSet::GetMaxHealthAttribute(), 100000.f);
					Asc->SetNumericAttributeBase(UHealthAttributeSet::GetHealthAttribute(), 100000.f);
				}
			}
			UClass* Class = CentaurTest::LoadBossClass();
			const APawn* Player = Target();
			if (!Class || !Player)
			{
				return false;
			}
			const double Lift = Class->GetDefaultObject<ACharacter>()->GetSimpleCollisionHalfHeight() - Player->GetSimpleCollisionHalfHeight();
			const FTransform Transform(FRotator(0.f, 180.f, 0.f), Player->GetActorLocation() + FVector(300.0, 0.0, Lift + 5.0));
			Boss = Server()->SpawnActorDeferred<AEnemyCentaur>(Class, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			Boss->AutoPossessAI = EAutoPossessAI::Disabled;
			Boss->FinishSpawning(Transform);
			Boss->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			return true;
		}

		bool SeesTheSlam()
		{
			const AEnemyCentaur* Copy = CopyIn(Clients()[0]);
			bSign |= Copy->GetTelegraph()->IsTelegraphing();
			bOverhead |= Copy->GetBucketPosition() == EEnemyCentaurBucket::Overhead;
			bFloor |= bOverhead && Copy->GetBucketPosition() == EEnemyCentaurBucket::Floor;
			bWave |= Count<AEnemyShockwave>(Clients()[0]) > 0;
			Missing = FString::Printf(TEXT("sign %d, overhead %d, floor %d, wave %d"), bSign, bOverhead, bFloor, bWave);
			return bSign && bOverhead && bFloor && bWave;
		}

		/** From wherever the way to the client's player is free. */
		bool Ram()
		{
			const UEnemyRamAbility* Ability = CastChecked<UEnemyRamAbility>(Boss->GetAbilities()->Find(EnemyTags::Ability_Ram));
			const FVector Goal = Target()->GetActorLocation();
			Boss->GetCharacterMovement()->bRunPhysicsWithNoController = true;
			for (double Yaw = 0.0; Yaw < 360.0; Yaw += 15.0)
			{
				const FRotator Facing(0.0, Yaw, 0.0);
				const FVector From = Goal - Facing.Vector() * (Ability->MinRange + 100.0);
				Boss->SetActorLocationAndRotation(FVector(From.X, From.Y, Boss->GetActorLocation().Z), Facing);
				if (Boss->GetAbilities()->Use(EnemyTags::Ability_Ram, Target()))
				{
					RamFrom = Boss->GetActorLocation();
					return true;
				}
			}
			Missing = TEXT("no free way or not ready");
			return false;
		}

		bool SeesTheRam()
		{
			const AEnemyCentaur* Copy = CopyIn(Clients()[0]);
			bPaws |= Copy->GetAct() == EEnemyCentaurAct::Paw;
			bGallops |= bPaws && Copy->GetAct() == EEnemyCentaurAct::Gallop;
			const double Way = FVector::Dist2D(Copy->GetActorLocation(), RamFrom);
			const bool bOver = !Boss->GetAbilities()->IsUsing(EnemyTags::Ability_Ram);
			const bool bThere = Copy->GetActorLocation().Equals(Boss->GetActorLocation(), 20.0);
			Missing = FString::Printf(TEXT("paws %d, gallops %d, way %.0f, over %d, in its place %d"), bPaws, bGallops, Way, bOver, bThere);
			return bPaws && bGallops && bOver && bThere && Way > 200.0;
		}

		/** A tank blown up, the last phase, a stun and a rocket on its way. */
		bool Wound()
		{
			FShotDamage Damage;
			Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, GetTank(*Boss)->GetHealthLeft() + 1.f);
			IShotDamageReceiver::FindOnActor(Boss.Get())->ReceiveShotDamage(Damage,
				FHitResult(Boss.Get(), GetTank(*Boss), GetTank(*Boss)->GetComponentLocation(), FVector::UpVector));
			UHealthComponent* Health = Boss->GetHealth();
			Health->Lose(Health->GetHealth() - Health->GetMaxHealth() * Boss->GetPhases()->Later.Last().HealthShare + 1.f);
			Boss->GetStagger()->Stagger(Lasting);
			const UEnemyRocketsAbility* Rockets = CastChecked<UEnemyRocketsAbility>(Boss->GetAbilities()->Find(EnemyTags::Ability_Rockets));
			const FVector From = Boss->GetActorLocation();
			AEnemyRocket::Launch(Rockets->RocketClass, *Boss, From, From + FVector(0.0, 600.0, 0.0), 0.f, Lasting);
			return !Boss->IsDead() && GetTank(*Boss)->HasExploded();
		}

		/** World's copy of the wounded boss is in the same state as the server's. */
		bool SeesTheWounded(const UWorld* World)
		{
			AEnemyCentaur* Copy = CopyIn(World);
			const TActorIterator<AEnemyRocket> Rocket(World);
			const TActorIterator<AEnemyRocket> Own(Server());
			if (!Copy || !Rocket || !Own)
			{
				Missing = FString::Printf(TEXT("boss %d, rocket %d"), Copy != nullptr, bool(Rocket));
				return false;
			}
			const UEnemyTankComponent* Tank = GetTank(*Copy);
			const bool bHole = Tank->HasExploded() && !Tank->IsVisible() && Tank->GetCollisionEnabled() == ECollisionEnabled::NoCollision;
			const UFXSystemComponent* Smoke = FindObjectFast<UFXSystemComponent>(Copy, TEXT("TankLeftSmoke"));
			const bool bSmokes = !FApp::CanEverRender() || (Smoke && Smoke->IsActive()); // no particles under -NullRHI
			const bool bPhase = Copy->GetPhases()->GetPhase() == Boss->GetPhases()->GetPhase();
			const bool bBare = !CentaurTest::IsInArmour(*Copy);
			const bool bBucket = Copy->GetBucketPosition() == EEnemyCentaurBucket::Floor
				&& Copy->GetBucket()->GetRelativeLocation().Equals(Boss->GetBucket()->GetRelativeLocation(), 1.0);
			const bool bLands = FMath::Abs(Rocket->GetTimeLeft() - Own->GetTimeLeft()) < 0.5f;
			const bool bHealth = FMath::IsNearlyEqual(Copy->GetHealth()->GetHealth(), Boss->GetHealth()->GetHealth(), 1.f);
			const FHudBoss& Bar = World->GetSubsystem<UBossStatusSubsystem>()->GetHudBoss();
			const bool bBar = Bar.IsFighting() && Bar.PhasesBegun == Bar.PhaseMarks.Num() && FMath::IsNearlyEqual(Bar.Health.Health, Boss->GetHealth()->GetHealth(), 1.f);
			Missing = FString::Printf(TEXT("bar %d, hole %d, smokes %d, phase %d, bare %d, bucket %d, stunned %d, rocket in time %d, health %d"), bBar, bHole, bSmokes, bPhase,
				bBare, bBucket, Copy->IsStaggered(), bLands, bHealth);
			return bBar && bHole && bSmokes && bPhase && bBare && bBucket && Copy->IsStaggered() && bLands && bHealth;
		}
	};

	/** World's copy of the beaten boss: nobody runs into it, one core is left in the whole tank, none in the other. */
	bool SeesTheBeaten(FNetFight& Fight, const UWorld* World)
	{
		const AEnemyCentaur* Copy = FNetFight::CopyIn(World);
		if (!Copy)
		{
			Fight.Missing = TEXT("no body");
			return false;
		}
		const UEnemyTankComponent* Whole = FindObjectFast<UEnemyTankComponent>(const_cast<AEnemyCentaur*>(Copy), TEXT("TankRight"));
		const UEnemyTankComponent* Gone = GetTank(*const_cast<AEnemyCentaur*>(Copy));
		const bool bFree = Copy->GetCapsuleComponent()->GetCollisionEnabled() == ECollisionEnabled::NoCollision;
		const bool bOffered = UEnemyTankComponent::FindForUser(*Copy, *Copy) == Whole;
		Fight.Missing = FString::Printf(TEXT("dead %d, no collision %d, cores %d and %d, offered %d"), Copy->IsDead(), bFree, Whole->GetCoresLeft(), Gone->GetCoresLeft(), bOffered);
		return Copy->IsDead() && bFree && Whole->GetCoresLeft() == 1 && Gone->GetCoresLeft() == 0 && bOffered;
	}

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FNetFight>& Fight, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, Fight, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			Fight->StepStarted = Fight->StepStarted == 0.0 ? Now : Fight->StepStarted;
			const bool bDone = Fight->bFailed || Condition();
			if (!bDone && Now - Fight->StepStarted > Timeout)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (%s)"), Timeout, *What, *Fight->Missing));
				Fight->bFailed = true;
			}
			if (bDone || Fight->bFailed)
			{
				Fight->StepStarted = 0.0;
				return true;
			}
			return false;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurNetTest, "TypicalShooter.Enemies.Centaur.Replicates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesCentaurNetTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurNetTest;
	const TSharedRef<FNetFight> Fight = MakeShared<FNetFight>();
	Fight->Saved = NetPIETest::FPlaySettings::Read();
	NetPIETest::FPlaySettings::ListenServerWithClient().Apply();
	EnemyWavesTestGuard::DisableEnemyWaves();
	TestMaps::StartPIE(TestMaps::Sandbox);

	WaitUntil(this, Fight, TEXT("A listen server with a client"), 30.0, []() { return FNetFight::Server() && FNetFight::Clients().Num() == 1 && FNetFight::Target(); });
	WaitUntil(this, Fight, TEXT("The boss in front of the client's player"), 1.0, [Fight]() { return Fight->Spawn(); });
	WaitUntil(this, Fight, TEXT("The client has its copy"), 10.0, []() { return FNetFight::CopyIn(FNetFight::Clients()[0]) != nullptr; });

	WaitUntil(this, Fight, TEXT("It slams"), 5.0, [Fight]() { return Fight->Boss->GetAbilities()->Use(EnemyTags::Ability_Slam, FNetFight::Target()); });
	WaitUntil(this, Fight, TEXT("The client sees all of the slam"), 10.0, [Fight]() { return Fight->SeesTheSlam(); });
	WaitUntil(this, Fight, TEXT("It rams"), 10.0, [Fight]() { return Fight->Ram(); });
	WaitUntil(this, Fight, TEXT("The client sees all of the ram"), 15.0, [Fight]() { return Fight->SeesTheRam(); });
	WaitUntil(this, Fight, TEXT("It fires its storm"), 10.0, [Fight]() { return Fight->Boss->GetAbilities()->Use(EnemyTags::Ability_Rockets, FNetFight::Target()); });
	WaitUntil(this, Fight, TEXT("The client sees every circle"), 5.0, []()
	{
		const int32 Circles = Count<AEnemyRocket>(FNetFight::Server());
		return Circles > 1 && Count<AEnemyRocket>(FNetFight::Clients()[0]) == Circles;
	});
	WaitUntil(this, Fight, TEXT("They are gone after it"), 10.0, []()
	{
		return Count<AEnemyRocket>(FNetFight::Server()) == 0 && Count<AEnemyRocket>(FNetFight::Clients()[0]) == 0;
	});

	WaitUntil(this, Fight, TEXT("Wounded, stunned, a rocket in the air"), 1.0, [Fight]() { return Fight->Wound(); });
	WaitUntil(this, Fight, TEXT("The client sees it"), 5.0, [Fight]() { return Fight->SeesTheWounded(FNetFight::Clients()[0]); });
	WaitUntil(this, Fight, TEXT("A third player joins"), 1.0, []() { GEditor->RequestLateJoin(); return true; });
	WaitUntil(this, Fight, TEXT("The third player is in"), 40.0, []() { return FNetFight::Clients().Num() == 2; });
	WaitUntil(this, Fight, TEXT("Both see the same boss"), 10.0, [Fight]()
	{
		return Fight->SeesTheWounded(FNetFight::Clients()[0]) && Fight->SeesTheWounded(FNetFight::Clients()[1]);
	});

	WaitUntil(this, Fight, TEXT("It dies"), 1.0, [Fight]()
	{
		Fight->Boss->GetHealth()->Lose(Fight->Boss->GetHealth()->GetMaxHealth());
		return Fight->Boss->IsDead();
	});
	WaitUntil(this, Fight, TEXT("Its rocket and its health bar are gone for everybody"), 5.0, []()
	{
		return !FNetFight::Clients().ContainsByPredicate([](const UWorld* World) { return Count<AEnemyRocket>(World) > 0
				|| World->GetSubsystem<UBossStatusSubsystem>()->GetHudBoss().IsFighting(); });
	});
	WaitUntil(this, Fight, TEXT("A core is taken out of it, a fourth player joins"), 1.0, [Fight]()
	{
		GEditor->RequestLateJoin();
		return Fight->Boss->TakeOut(*FNetFight::Target()) != nullptr;
	});
	WaitUntil(this, Fight, TEXT("The fourth player is in"), 40.0, []() { return FNetFight::Clients().Num() == 3; });
	WaitUntil(this, Fight, TEXT("Everybody sees the same body"), 10.0, [Fight]()
	{
		return !FNetFight::Clients().ContainsByPredicate([Fight](const UWorld* World) { return !SeesTheBeaten(*Fight, World); });
	});

	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	EnemyWavesTestGuard::RestoreEnemyWaves();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Fight]()
	{
		Fight->Saved.Apply();
		return true;
	}));
	return true;
}

#endif
