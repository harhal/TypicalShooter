// The whole fight with the centaur on the first level of the run (BossCentaur R22) in Play In Editor on Lvl_Rooms: the player
// enters the boss arena, the boss comes with his health bar, uses all of his attacks there, loses his tanks, dies and leaves the
// key card.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Algo/AllOf.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyTankComponent.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "EngineUtils.h"
#include "LevelGen/LevelKeyCard.h"
#include "LevelGen/Rooms/LevelRoomsBuilder.h"
#include "Run/RunDefinition.h"
#include "Shooting/HealthComponent.h"
#include "Tests/EnemiesCentaurTestFixture.h"
#include "Tests/PIETestWorld.h"
#include "Tests/PlayerMortalityTestGuard.h"
#include "Tests/TestMaps.h"
#include "UI/CombatHud/BossStatusSubsystem.h"

namespace EnemiesCentaurFlowTest
{
	struct FFight
	{
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<APawn> Player;
		TWeakObjectPtr<ALevelRoomsBuilder> Builder;
		TWeakObjectPtr<AEnemyCentaur> Boss;
		TSet<FGameplayTag> Used;
		double Moved = 0.0;
		bool bFar = false;
		double StepStarted = 0.0;
		bool bFailed = false;

		bool TryResolve()
		{
			World = PIETestWorld::FindAuthority();
			if (!World.IsValid())
			{
				return false;
			}
			PIETestWorld::RemoveOtherPlayerPawns(*World);
			const APlayerController* Controller = World->GetFirstPlayerController();
			Player = Controller ? Controller->GetPawn() : nullptr;
			const TActorIterator<ALevelRoomsBuilder> It(World.Get());
			Builder = It ? *It : nullptr;
			return Player.IsValid() && Builder.IsValid() && Builder->GetPieces().Num() > 0;
		}

		/** On a cell of the boss arena with room, the farthest from From or the nearest beyond the bucket's reach. */
		bool PlacePlayer(const FVector& From, const bool bFarthest) const
		{
			const FLevelRoomLayout& Layout = Builder->GetLayout();
			TArray<FVector> Places;
			for (const FLevelCell& Cell : Layout.Blocks[Layout.BossArena].Cells)
			{
				Places.Add(Builder->GetGeometry().GetCellLocation(Cell) + FVector(0.0, 0.0, 100.0));
			}
			Places.RemoveAll([&From](const FVector& Place) { return FVector::Dist2D(Place, From) < 400.0; });
			Algo::Sort(Places, [&From, bFarthest](const FVector& A, const FVector& B)
			{
				const double ToA = FVector::DistSquared2D(A, From);
				const double ToB = FVector::DistSquared2D(B, From);
				return bFarthest ? ToA > ToB : ToA < ToB;
			});
			return Places.ContainsByPredicate([this](const FVector& Place) { return Player->TeleportTo(Place, FRotator::ZeroRotator); });
		}

		bool FindBoss()
		{
			const TActorIterator<AEnemyCharacter> It(World.Get());
			Boss = It ? Cast<AEnemyCentaur>(*It) : nullptr;
			return Boss.IsValid();
		}

		/** The player is now far, now near; every attack is noted. */
		bool UsesEveryAttack()
		{
			const double Now = FPlatformTime::Seconds();
			if (Now - Moved > 6.0)
			{
				Moved = Now;
				bFar = !bFar;
				PlacePlayer(Boss->GetActorLocation(), bFar);
			}
			const TArray<FGameplayTag> All = {EnemyTags::Ability_Slam, EnemyTags::Ability_Rockets, EnemyTags::Ability_Ram};
			for (const FGameplayTag& Tag : All)
			{
				if (Boss->GetAbilities()->IsUsing(Tag))
				{
					Used.Add(Tag);
				}
			}
			return Used.Num() == All.Num();
		}

		bool BlowUpTanks() const
		{
			TInlineComponentArray<UEnemyTankComponent*> Tanks(Boss.Get());
			for (UEnemyTankComponent* Tank : Tanks)
			{
				FShotDamage Damage;
				Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Tank->GetHealthLeft() + 1.f);
				IShotDamageReceiver::FindOnActor(Boss.Get())->ReceiveShotDamage(Damage, FHitResult(Boss.Get(), Tank, Tank->GetComponentLocation(), FVector::UpVector));
			}
			return Algo::AllOf(Tanks, [](const UEnemyTankComponent* Tank) { return Tank->HasExploded(); }) && !Boss->IsDead();
		}

		FString Describe() const
		{
			FString Text;
			for (const FGameplayTag& Tag : Used)
			{
				Text += Tag.ToString() + TEXT(" ");
			}
			return Boss.IsValid() ? Text + Boss->GetActorLocation().ToString() : TEXT("no boss");
		}

		bool IsCard(const ELevelKeyCardState State) const
		{
			const ALevelKeyCard* Card = Builder->GetKeyCard();
			return Card && Card->GetCardState() == State && !Card->IsHidden();
		}

		bool IsBarShown() const { return World->GetSubsystem<UBossStatusSubsystem>()->GetHudBoss().IsFighting(); }
	};

	void WaitUntil(FAutomationTestBase* Test, const TSharedRef<FFight>& Fight, const FString& What, const double Timeout, TFunction<bool()> Condition)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Test, Fight, What, Timeout, Condition = MoveTemp(Condition)]()
		{
			const double Now = FPlatformTime::Seconds();
			Fight->StepStarted = Fight->StepStarted == 0.0 ? Now : Fight->StepStarted;
			const bool bDone = Fight->bFailed || Condition();
			if (!bDone && Now - Fight->StepStarted <= Timeout)
			{
				return false;
			}
			if (!bDone)
			{
				Test->AddError(FString::Printf(TEXT("Not within %.0f s: %s (%s)"), Timeout, *What, *Fight->Describe()));
				Fight->bFailed = true;
			}
			else if (!Fight->bFailed)
			{
				Test->AddInfo(FString::Printf(TEXT("%s (%.1f s)"), *What, Now - Fight->StepStarted));
			}
			Fight->StepStarted = 0.0;
			return true;
		}));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurFlowTest, "TypicalShooter.Enemies.Centaur.Flow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesCentaurFlowTest::RunTest(const FString& Parameters)
{
	using namespace EnemiesCentaurFlowTest;
	const TSharedRef<FFight> Fight = MakeShared<FFight>();
	AEnemyWaveSpawner::SetWavesEnabled(true);
	PlayerMortalityTestGuard::KeepPlayersImmortal();
	TestMaps::StartPIE(TestMaps::Rooms);
	WaitUntil(this, Fight, TEXT("The first level is built"), 20.0, [Fight]() { return Fight->TryResolve(); });
	WaitUntil(this, Fight, TEXT("The player is in the boss arena, no bar yet"), 1.0, [Fight]()
	{
		return !Fight->IsBarShown() && Fight->PlacePlayer(Fight->Player->GetActorLocation(), false);
	});
	WaitUntil(this, Fight, TEXT("The centaur comes"), 10.0, [Fight]() { return Fight->FindBoss(); });
	WaitUntil(this, Fight, TEXT("His health bar is shown"), 1.0, [Fight]() { return Fight->IsBarShown(); });
	WaitUntil(this, Fight, TEXT("He uses every attack on his arena"), 90.0, [Fight]() { return Fight->UsesEveryAttack(); });
	WaitUntil(this, Fight, TEXT("Both tanks blown up: he fights on"), 1.0, [Fight]() { return Fight->BlowUpTanks(); });
	WaitUntil(this, Fight, TEXT("The key card still hangs on him"), 1.0, [Fight]() { return Fight->IsCard(ELevelKeyCardState::OnBoss); });
	WaitUntil(this, Fight, TEXT("Shot down"), 1.0, [Fight]()
	{
		Fight->Boss->GetHealth()->Lose(Fight->Boss->GetHealth()->GetMaxHealth());
		return Fight->Boss->IsDead();
	});
	WaitUntil(this, Fight, TEXT("The bar is gone, the key card lies on the arena"), 10.0, [Fight]()
	{
		return !Fight->IsBarShown() && Fight->IsCard(ELevelKeyCardState::Lying);
	});
	ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
	PlayerMortalityTestGuard::RestoreMortality();
	return true;
}

#endif
