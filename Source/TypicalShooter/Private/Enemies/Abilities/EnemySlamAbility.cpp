#include "Enemies/Abilities/EnemySlamAbility.h"

#include "Enemies/EnemyBodyPartComponent.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/Types/EnemyCentaur.h"
#include "Enemies/Types/EnemyShockwave.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Misc/DataValidation.h"
#include "Shooting/ShootingTags.h"
#include "Shooting/ShotDamage.h"
#include "Shooting/ShotDamageReceiver.h"
#include "Shooting/Smashable.h"

AEnemyCentaur* UEnemySlamAbility::GetCentaur() const
{
	return Cast<AEnemyCentaur>(GetEnemy());
}

bool UEnemySlamAbility::CanReach(const AEnemyCharacter& Enemy, const AActor* InTarget) const
{
	if (!InTarget || Enemy.IsDead())
	{
		return false;
	}
	const FVector ToTarget = (InTarget->GetActorLocation() - Enemy.GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	const double InFront = FMath::Cos(FMath::DegreesToRadians(FrontHalfAngle));
	return ToTarget.Size() <= Range && (ToTarget.GetSafeNormal() | Enemy.GetActorForwardVector()) >= InFront;
}

void UEnemySlamAbility::SwingUp()
{
	if (AEnemyCentaur* Centaur = GetCentaur())
	{
		Centaur->MoveBucket(EEnemyCentaurBucket::Overhead);
		Centaur->SetAct(EEnemyCentaurAct::Swing, WindUpTime);
		HoldFacing(false);
	}
}

TArray<AActor*> UEnemySlamAbility::FindStruck(const AEnemyCentaur& Centaur) const
{
	const float Half = 0.5f * StrikeLength;
	const FVector Center = Centaur.GetActorLocation() + Centaur.GetActorForwardVector() * Half;
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemySlam), false, &Centaur);
	Centaur.GetWorld()->OverlapMultiByObjectType(Overlaps, Center, Centaur.GetActorQuat(), FCollisionObjectQueryParams::AllObjects,
		FCollisionShape::MakeBox(FVector(Half, 0.5f * StrikeWidth, Centaur.GetSimpleCollisionHalfHeight())), Params);
	TArray<AActor*> Struck;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (AActor* Actor = Overlap.GetActor())
		{
			Struck.AddUnique(Actor);
		}
	}
	return Struck;
}

void UEnemySlamAbility::Strike()
{
	AEnemyCentaur* Centaur = GetCentaur();
	if (!Centaur)
	{
		return;
	}
	++BlowsStruck;
	HoldFacing(true);
	Centaur->MoveBucket(EEnemyCentaurBucket::Floor);
	Centaur->SetAct(EEnemyCentaurAct::Strike);
	const TArray<AActor*> Struck = FindStruck(*Centaur);
	// Cover first: it does not save whoever is behind it.
	for (AActor* Actor : Struck)
	{
		if (ISmashable* Smashable = Cast<ISmashable>(Actor))
		{
			Smashable->Smash();
		}
	}
	FShotDamage Damage;
	Damage.Amounts.Add(ShootingTags::Damage_Type_Physical, StrikeDamage * GetDefault<UEnemyLevelSettings>()->GetDamageMultiplier(Centaur->GetEnemyLevel()));
	Damage.Instigator = Centaur;
	for (AActor* Actor : Struck)
	{
		IShotDamageReceiver* Receiver = Actor->IsA<APawn>() && !Actor->IsA<AEnemyCharacter>() ? IShotDamageReceiver::FindOnActor(Actor) : nullptr;
		if (Receiver && IsWayFree(*Centaur, *Actor))
		{
			Receiver->ReceiveShotDamage(Damage, FHitResult(Actor, nullptr, Actor->GetActorLocation(), Centaur->GetActorForwardVector()));
		}
	}
}

AEnemyShockwave* UEnemySlamAbility::LaunchWave()
{
	AEnemyCentaur* Centaur = GetCentaur();
	if (!Centaur)
	{
		return nullptr;
	}
	const FVector Bucket = Centaur->GetBucket()->GetComponentLocation();
	const FVector Floor(Bucket.X, Bucket.Y, Centaur->GetActorLocation().Z - Centaur->GetSimpleCollisionHalfHeight());
	return AEnemyShockwave::Launch(WaveClass, *Centaur, Floor, Centaur->GetActorRotation().Yaw);
}

void UEnemySlamAbility::OnStarted(AEnemyCharacter& Enemy)
{
	Super::OnStarted(Enemy);
	BlowsStruck = 0;
}

void UEnemySlamAbility::OnEnded(AEnemyCharacter& Enemy, const bool bBroken)
{
	if (AEnemyCentaur* Centaur = Cast<AEnemyCentaur>(&Enemy))
	{
		Centaur->MoveBucket(EEnemyCentaurBucket::Guard);
		Centaur->SetAct(EEnemyCentaurAct::None);
	}
	Super::OnEnded(Enemy, bBroken);
}

#if WITH_EDITOR
EDataValidationResult UEnemySlamAbility::IsDataValid(FDataValidationContext& Context) const
{
	if (Range <= 0.f || FrontHalfAngle <= 0.f)
	{
		Context.AddError(INVTEXT("The slam is never used: Range, Front Half Angle."));
	}
	if (StrikeLength <= 0.f || StrikeWidth <= 0.f || StrikeDamage <= 0.f || !WaveClass || Blows <= 0)
	{
		Context.AddError(INVTEXT("The slam does nothing: Strike Length, Strike Width, Strike Damage, Wave Class, Blows."));
	}
	if (WindUpTime <= 0.f || RecoverTime <= 0.f || BlowPause <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot answer the slam: Wind Up Time, Recover Time, Blow Pause."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
