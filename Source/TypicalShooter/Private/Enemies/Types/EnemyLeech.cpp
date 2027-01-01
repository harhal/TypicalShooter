#include "Enemies/Types/EnemyLeech.h"

#include "Blood/BloodPuddle.h"
#include "Blood/BloodPuddleSubsystem.h"
#include "Blood/BloodTankComponent.h"
#include "Animation/DeathRagdollComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Enemies/EnemyPrey.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Shooting/GasDamageReceiverComponent.h"
#include "Shooting/ShotDamage.h"

AEnemyLeech::AEnemyLeech(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.DoNotCreateDefaultSubobject(TEXT("Head Weak Spot")))
{
	bFightsInGroup = false;
	bCanRetreat = false;
	GetDeathRagdoll()->bRagdollOnDeath = true; // until its new body comes with a death of its own
	CombatOrientation = EEnemyOrientationMode::OrientToMovement;
	Tank = CreateDefaultSubobject<UBloodTankComponent>(TEXT("Tank"));
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	TankLevel = CreateDefaultSubobject<USceneComponent>(TEXT("Tank Level"));
	TankLevel->SetupAttachment(GetCapsuleComponent());
	TankBlood = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tank Blood"));
	TankBlood->SetupAttachment(TankLevel);
	TankBlood->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

void AEnemyLeech::BeginPlay()
{
	Super::BeginPlay();
	Speed = GetCharacterMovement()->MaxWalkSpeed;
	Tank->GetChangedDelegate().AddUObject(this, &AEnemyLeech::HandleTankChanged);
	HandleTankChanged();
	if (HasAuthority())
	{
		GetDiedDelegate().AddUObject(this, &AEnemyLeech::SpillTank);
		if (UGasDamageReceiverComponent* Receiver = FindComponentByClass<UGasDamageReceiverComponent>())
		{
			Receiver->GetDamageReceivedDelegate().AddUObject(this, &AEnemyLeech::HandleDamage);
		}
	}
}

APawn* AEnemyLeech::GetProvoker() const
{
	APawn* Shooter = Provoker.Get();
	const bool bRemembers = Shooter && !Tank->IsFull() && GetWorld()->GetTimeSeconds() < ProvokedUntil;
	return bRemembers && EnemyPrey::FindLiving(*GetWorld()).Contains(Shooter) ? Shooter : nullptr;
}

AActor* AEnemyLeech::ChooseTarget() const
{
	if (Tank->IsFull())
	{
		return nullptr;
	}
	APawn* Shooter = GetProvoker();
	return Shooter ? static_cast<AActor*>(Shooter) : FindNearestPuddle();
}

ABloodPuddle* AEnemyLeech::FindNearestPuddle() const
{
	const UBloodPuddleSubsystem* Blood = GetWorld()->GetSubsystem<UBloodPuddleSubsystem>();
	ABloodPuddle* Nearest = nullptr;
	double NearestDistSq = TNumericLimits<double>::Max();
	for (ABloodPuddle* Puddle : Blood ? Blood->GetPuddles() : TArray<ABloodPuddle*>())
	{
		const double DistSq = FVector::DistSquared(Puddle->GetActorLocation(), GetActorLocation());
		if (DistSq < NearestDistSq && !Skipped.Contains(Puddle))
		{
			Nearest = Puddle;
			NearestDistSq = DistSq;
		}
	}
	return Nearest;
}

void AEnemyLeech::SkipTarget(const AActor& Unreachable)
{
	if (&Unreachable == Provoker.Get())
	{
		ForgetProvoker();
		return;
	}
	Skipped.RemoveAll([](const TWeakObjectPtr<const AActor>& Actor) { return !Actor.IsValid(); });
	Skipped.AddUnique(&Unreachable);
}

void AEnemyLeech::HandleDamage(const FShotDamage& Damage, const FHitResult& Hit)
{
	APawn* Shooter = Cast<APawn>(Damage.Instigator.Get());
	if (EnemyPrey::FindLiving(*GetWorld()).Contains(Shooter))
	{
		Provoker = Shooter;
		ProvokedUntil = GetWorld()->GetTimeSeconds() + ProvokedTime;
	}
}

void AEnemyLeech::HandleTankChanged()
{
	const float Share = Tank->GetFilledShare();
	TankLevel->SetVisibility(Share > 0.f, true);
	TankLevel->SetRelativeScale3D(FVector(FMath::Max(Share, UE_KINDA_SMALL_NUMBER), 1.f, 1.f));
	GetCharacterMovement()->MaxWalkSpeed = Speed * (Tank->IsFull() ? FullSpeedShare : 1.f);
}

void AEnemyLeech::SpillTank(AEnemyCharacter* Dead)
{
	UBloodPuddleSubsystem* Blood = GetWorld()->GetSubsystem<UBloodPuddleSubsystem>();
	const float Portions = Tank->TakeAll();
	if (Blood && Portions > 0.f)
	{
		Blood->Spill(GetActorLocation(), Portions);
	}
}

bool AEnemyLeech::HoldOn(APawn& Victim)
{
	if (bHoldsOn)
	{
		return false;
	}
	bHoldsOn = true;
	OnRep_HoldsOn();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	AttachToComponent(Victim.GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
	SetActorRelativeLocation(HoldOffset);
	return true;
}

void AEnemyLeech::LetGo()
{
	if (!bHoldsOn)
	{
		return;
	}
	const AActor* Victim = GetAttachParentActor();
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	if (Victim)
	{
		// Out of the victim's capsule, or the two would push each other.
		const FVector Aside = (GetActorLocation() - Victim->GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, Victim->GetActorForwardVector());
		const double Apart = Victim->GetSimpleCollisionRadius() + GetSimpleCollisionRadius() + 1.0;
		const FVector Beside(FVector2D(Victim->GetActorLocation() + Apart * Aside), GetActorLocation().Z);
		TeleportTo(Beside, FRotator(0.0, Aside.Rotation().Yaw, 0.0));
	}
	bHoldsOn = false;
	OnRep_HoldsOn();
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
}

void AEnemyLeech::OnRep_HoldsOn()
{
	// On every machine: the player it hangs on walks on, shots still hit it.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, bHoldsOn ? ECR_Ignore : ECR_Block);
}

void AEnemyLeech::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyLeech, bHoldsOn);
}

#if WITH_EDITOR
EDataValidationResult AEnemyLeech::IsDataValid(FDataValidationContext& Context) const
{
	if (Tank->Capacity <= 0.f)
	{
		Context.AddError(INVTEXT("The leech has no room for blood: Tank -> Capacity."));
	}
	if (ProvokedTime <= 0.f || FullSpeedShare <= 0.f)
	{
		Context.AddError(INVTEXT("The leech needs Provoked Time and Full Speed Share."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
