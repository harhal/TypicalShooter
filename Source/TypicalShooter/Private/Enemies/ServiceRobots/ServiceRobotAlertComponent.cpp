#include "Enemies/ServiceRobots/ServiceRobotAlertComponent.h"

#include "AbilitySystemComponent.h"
#include "Enemies/Abilities/EnemyTags.h"
#include "Enemies/EnemyCharacter.h"
#include "Enemies/EnemyDirectorSubsystem.h"
#include "Enemies/EnemyPrey.h"
#include "Enemies/ServiceRobots/ServiceRobotAlert.h"
#include "Enemies/ServiceRobots/ServiceRobotSettings.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "Recycling/ServiceRobotComponent.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/ShotDamage.h"

UServiceRobotAlertComponent::UServiceRobotAlertComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UServiceRobotAlertComponent::BeginPlay()
{
	Super::BeginPlay();
	SetComponentTickEnabled(GetOwner()->HasAuthority());
	if (UGasDamageReceiverComponent* Receiver = GetOwner()->FindComponentByClass<UGasDamageReceiverComponent>(); Receiver && GetOwner()->HasAuthority())
	{
		Receiver->GetDamageReceivedDelegate().AddUObject(this, &UServiceRobotAlertComponent::HandleDamage);
	}
}

void UServiceRobotAlertComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AEnemyCharacter* Robot = Cast<AEnemyCharacter>(GetOwner());
	if (!Robot || Robot->IsDead())
	{
		return;
	}
	const UServiceRobotComponent* Service = Robot->FindComponentByClass<UServiceRobotComponent>();
	ServiceRobotAlert::FFacts Facts;
	Facts.GuardsTarget = FindGuardsTarget();
	Facts.Shooter = EnemyPrey::FindLiving(*GetWorld()).Contains(Shooter.Get()) ? Shooter.Get() : nullptr;
	Facts.SecondsSinceShot = GetWorld()->GetTimeSeconds() - ShotAt;
	Facts.bInStation = Service && Service->GetDockPhase() == EDockPhase::Inside;
	Foe = ServiceRobotAlert::ChooseFoe(Facts, GrudgeTime);
	SetAttacking(Foe.IsValid());
}

void UServiceRobotAlertComponent::Provoke(APawn& InShooter)
{
	Shooter = &InShooter;
	ShotAt = GetWorld()->GetTimeSeconds();
}

void UServiceRobotAlertComponent::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	APawn* By = Cast<APawn>(Damage.Instigator.Get());
	if (!EnemyPrey::FindLiving(*GetWorld()).Contains(By))
	{
		return;
	}
	for (TActorIterator<AEnemyCharacter> Robot(GetWorld()); Robot; ++Robot)
	{
		UServiceRobotAlertComponent* Alert = Robot->FindComponentByClass<UServiceRobotAlertComponent>();
		if (Alert && (Alert == this || FVector::Dist(Robot->GetActorLocation(), GetOwner()->GetActorLocation()) <= GrudgeRadius))
		{
			Alert->Provoke(*By);
		}
	}
}

APawn* UServiceRobotAlertComponent::FindGuardsTarget() const
{
	const UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	APawn* Target = nullptr;
	double NearestDistSq = TNumericLimits<double>::Max();
	for (const AEnemyCharacter* Enemy : Director ? Director->GetEnemies() : TArray<AEnemyCharacter*>())
	{
		const FEnemyAssignment* Assignment = GetDefault<UServiceRobotSettings>()->IsGuard(*Enemy) ? Director->GetAssignment(Enemy) : nullptr;
		const double DistSq = FVector::DistSquared(Enemy->GetActorLocation(), GetOwner()->GetActorLocation());
		if (Assignment && Assignment->Target.IsValid() && DistSq < NearestDistSq)
		{
			Target = Assignment->Target.Get();
			NearestDistSq = DistSq;
		}
	}
	return Target;
}

void UServiceRobotAlertComponent::SetAttacking(const bool bNow)
{
	if (bAttacking == bNow)
	{
		return;
	}
	bAttacking = bNow;
	AEnemyCharacter& Robot = *CastChecked<AEnemyCharacter>(GetOwner());
	Robot.bFightsInGroup = bNow;
	Robot.GetAbilitySystemComponent()->SetLooseGameplayTagCount(EnemyTags::State_Hostile, bNow ? 1 : 0);
	UEnemyDirectorSubsystem* Director = GetWorld()->GetSubsystem<UEnemyDirectorSubsystem>();
	if (Director && bNow)
	{
		Director->Register(&Robot);
	}
	else if (Director)
	{
		Director->Unregister(&Robot);
	}
	if (UServiceRobotComponent* Service = bNow ? Robot.FindComponentByClass<UServiceRobotComponent>() : nullptr)
	{
		Service->LeaveStation();
	}
	OnRep_Attacking();
}

void UServiceRobotAlertComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UServiceRobotAlertComponent, bAttacking);
}
