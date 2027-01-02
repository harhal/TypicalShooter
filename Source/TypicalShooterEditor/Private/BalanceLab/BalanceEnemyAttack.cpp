#include "BalanceLab/BalanceEnemyAttack.h"

#include "BalanceLab/BalanceLabSettings.h"
#include "BalanceLab/BalanceSetup.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyDashAbility.h"
#include "Enemies/Abilities/EnemyGripAbility.h"
#include "Enemies/Abilities/EnemyLungeAbility.h"
#include "Enemies/Abilities/EnemyMarkAbility.h"
#include "Enemies/Abilities/EnemyTieStingAbility.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyHazardZone.h"
#include "Enemies/Types/EnemyImpDrone.h"
#include "Enemies/Types/EnemyPlasmaPool.h"
#include "Enemies/Types/EnemyTieParasite.h"
#include "NeoPlasma/NeoPlasmaCore.h"
#include "NeoPlasma/PlasmedEffect.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "Shooting/AttackGameplayAbility.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotExplosion.h"

namespace BalanceEnemyAttacksPrivate
{
	/** Defaults of the enemy's ability of this kind, null if it has none. */
	template <class TAbility>
	const TAbility* FindAbility(const AEnemyCharacter& Enemy)
	{
		for (const TSubclassOf<UEnemyAbility>& Class : Enemy.GetAbilities()->Abilities)
		{
			if (Class && Class->IsChildOf<TAbility>())
			{
				return Class->GetDefaultObject<TAbility>();
			}
		}
		return nullptr;
	}

	/** Bursts of the attack ability: every projectile is a hit. */
	FBalanceAttackCycle MakeShooting(const AEnemyCharacter& Enemy, const int32 Level)
	{
		TArray<FAttackStatBonus> BaseStats = Enemy.AttackStats;
		for (FAttackStatBonus& Stat : BaseStats)
		{
			Stat.Value *= GetDefault<UEnemyLevelSettings>()->GetAttackMultiplier(Stat.Attribute, Level);
		}
		const FAttackStats Stats = BalanceSetup::ResolveAttack(BaseStats);
		const int32 NumProjectiles = Enemy.AttackAbility.GetDefaultObject()->Pattern.GetNumProjectiles();
		FBalanceAttackCycle Cycle;
		Cycle.Damage = Stats.Damage;
		for (int32 Shot = 0; Shot < Stats.ShotsPerBurst; ++Shot)
		{
			for (int32 Projectile = 0; Projectile < NumProjectiles; ++Projectile)
			{
				Cycle.HitTimes.Add(Shot * Stats.ShotInterval);
			}
		}
		Cycle.Length = FMath::Max(Stats.ShotsPerBurst - 1, 0) * Stats.ShotInterval + Stats.BurstInterval;
		return Cycle;
	}

	FBalanceAttackCycle MakeCycle(const float Damage, const int32 Level)
	{
		FBalanceAttackCycle Cycle;
		Cycle.Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, Damage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Level));
		return Cycle;
	}

	/** Damage steps Interval apart from Start on, the last one no later than Start + Duration. */
	void AddSteps(TArray<float>& Times, const float Start, const float Duration, const float Interval)
	{
		const int32 NumSteps = FMath::FloorToInt32(Duration / Interval + KINDA_SMALL_NUMBER);
		for (int32 Step = 1; Step <= NumSteps; ++Step)
		{
			Times.Add(Start + Step * Interval);
		}
	}

	/** Crouch, lunge, bite, recover. The dog stays next to a standing player: its lunges are the shortest. */
	FBalanceAttackCycle MakeBite(const UEnemyLungeAbility& Lunge, const int32 Level)
	{
		FBalanceAttackCycle Cycle = MakeCycle(Lunge.BiteDamage, Level);
		Cycle.HitTimes = { Lunge.WindUpTime + Lunge.MinLungeTime };
		Cycle.Length = Cycle.HitTimes[0] + Lunge.RecoverTime + Lunge.Cooldown;
		return Cycle;
	}

	/** The scavenger holds the player to the end: the damage of its bite comes in parts. */
	FBalanceAttackCycle MakeGrip(const UEnemyGripAbility& Grip, const int32 Level)
	{
		FBalanceAttackCycle Bite = MakeBite(Grip, Level);
		const float Caught = Bite.HitTimes[0];
		Bite.HitTimes.Reset();
		AddSteps(Bite.HitTimes, Caught, Grip.GrindTime, FMath::Max(Grip.DamageInterval, UBalanceLabSettings::Get().MinInterval));
		Bite.Damage.Scale(1.f / FMath::Max(Bite.HitTimes.Num(), 1));
		Bite.Length += Grip.GrindTime;
		return Bite;
	}

	/** The player stays in the pool of plasma the blast leaves until it goes out; the status burns on after that, the same at every level. */
	void AddPool(FBalanceAttackCycle& Cycle, const FNeoPlasmaBlast& Blast)
	{
		const AEnemyPlasmaPool* Pool = Blast.PoolClass ? Cast<AEnemyPlasmaPool>(Blast.PoolClass->GetDefaultObject()) : nullptr;
		if (const UPlasmedEffect* Status = Pool ? Pool->Status.GetDefaultObject() : nullptr)
		{
			const float MinInterval = UBalanceLabSettings::Get().MinInterval;
			const float Given = FMath::Max(Pool->DamageInterval, MinInterval);
			Cycle.BurnDamage = Status->GetPeriodDamage();
			AddSteps(Cycle.BurnTimes, Cycle.CommitTime + Given, Pool->PoolTime - Given + Status->GetDuration(), FMath::Max(Status->GetPeriod(), MinInterval));
		}
	}

	/** Hover, dash from its full reach, fuse, blast at contact distance. */
	FBalanceAttackCycle MakeBlast(const AEnemyImpDrone& Drone, const UEnemyDashAbility& Dash, const int32 Level)
	{
		FRadialDamageExplosion Blast;
		Blast.EdgeDamageShare = Drone.GetBlast().EdgeShare;
		const float Share = Blast.GetShare(Dash.ContactDistance, Drone.GetBlast().Radius);
		const float DashTime = FMath::Clamp((Dash.Range - Dash.ContactDistance) / Dash.DashSpeed, 0.f, Dash.MaxDashTime);
		FBalanceAttackCycle Cycle = MakeCycle(Drone.GetBlast().Damage * Share, Level);
		Cycle.HitTimes = { Dash.DashWindUp + DashTime + Dash.FuseTime };
		Cycle.Length = Cycle.HitTimes[0];
		Cycle.CommitTime = Cycle.HitTimes[0];
		AddPool(Cycle, Drone.GetBlast());
		Cycle.bOnce = true;
		return Cycle;
	}

	/** The mark burns on while the caster already waits for the next cast. */
	FBalanceAttackCycle MakeCast(const UEnemyMarkAbility& Mark, const int32 Level)
	{
		const TSubclassOf<AEnemyHazardZone> ZoneClass = Mark.ZoneClass ? Mark.ZoneClass : TSubclassOf<AEnemyHazardZone>(AEnemyHazardZone::StaticClass());
		const float Interval = FMath::Max(ZoneClass.GetDefaultObject()->DamageInterval, UBalanceLabSettings::Get().MinInterval);
		FBalanceAttackCycle Cycle = MakeCycle(Mark.ZoneDamagePerSecond * Interval, Level);
		AddSteps(Cycle.HitTimes, Mark.MarkDelay, Mark.ZoneTime, Interval);
		Cycle.CommitTime = Mark.MarkDelay;
		Cycle.Length = Mark.MarkDelay + Mark.Cooldown;
		return Cycle;
	}

	/** The tie parasite strikes from its worker if it comes on one, else from the floor; the tip meets the player near its full length. */
	FBalanceAttackCycle MakeSting(const AEnemyTieParasite& Parasite, const int32 Level)
	{
		for (const TSubclassOf<UEnemyAbility>& Class : Parasite.GetAbilities()->Abilities)
		{
			const UEnemyTieStingAbility* Sting = Cast<UEnemyTieStingAbility>(Class.GetDefaultObject());
			if (Sting && Sting->bFromHost == (Parasite.HostClass != nullptr))
			{
				FBalanceAttackCycle Cycle = MakeCycle(Sting->Damage, Level);
				Cycle.HitTimes = { Sting->RaiseTime + Sting->ExtendTime };
				Cycle.Length = Cycle.HitTimes[0] + Sting->RetractTime + Sting->Cooldown;
				return Cycle;
			}
		}
		return FBalanceAttackCycle();
	}
}

FBalanceAttackCycle BalanceEnemyAttacks::Resolve(const AEnemyCharacter& Defaults, const int32 Level)
{
	using namespace BalanceEnemyAttacksPrivate;
	if (const UEnemyGripAbility* Grip = FindAbility<UEnemyGripAbility>(Defaults))
	{
		return MakeGrip(*Grip, Level);
	}
	if (const UEnemyLungeAbility* Lunge = FindAbility<UEnemyLungeAbility>(Defaults))
	{
		return MakeBite(*Lunge, Level);
	}
	const AEnemyImpDrone* Drone = Cast<AEnemyImpDrone>(&Defaults);
	if (const UEnemyDashAbility* Dash = Drone ? FindAbility<UEnemyDashAbility>(Defaults) : nullptr)
	{
		return MakeBlast(*Drone, *Dash, Level);
	}
	if (const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(&Defaults))
	{
		return MakeSting(*Parasite, Level);
	}
	if (const UEnemyMarkAbility* Mark = FindAbility<UEnemyMarkAbility>(Defaults))
	{
		return MakeCast(*Mark, Level);
	}
	return Defaults.AttackAbility ? MakeShooting(Defaults, Level) : FBalanceAttackCycle();
}
