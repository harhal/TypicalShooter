#include "Enemies/Types/EnemyTieParasite.h"

#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Abilities/EnemyAbilitiesComponent.h"
#include "Enemies/Abilities/EnemyTieStingAbility.h"
#include "Enemies/EnemyLevelSettings.h"
#include "Enemies/EnemyMaterializationComponent.h"
#include "Enemies/EnemyWaveSpawner.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "Enemies/Types/TieHostComponent.h"
#include "Enemies/Types/TieHosts.h"
#include "Enemies/Types/TieStingComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "OfficeWorkers/LaidOffSign.h"
#include "OfficeWorkers/OfficeWorker.h"
#include "OfficeWorkers/OfficeWorkerDriveComponent.h"
#include "OfficeWorkers/OfficeWorkerKit.h"
#include "OfficeWorkers/OfficeWorkerLayOffComponent.h"
#include "Push/Push.h"
#include "Push/PushSettings.h"
#include "Push/PushableComponent.h"
#include "Shooting/ShotDamage.h"

AEnemyTieParasite::AEnemyTieParasite(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.DoNotCreateDefaultSubobject(TEXT("Head Weak Spot")))
{
	bCanRetreat = false;
	CombatOrientation = EEnemyOrientationMode::OrientToMovement;
	Telegraph = CreateDefaultSubobject<UEnemyTelegraphComponent>(TEXT("Telegraph"));
	Sting = CreateDefaultSubobject<UTieStingComponent>(TEXT("Sting"));
	Sting->SetupAttachment(GetCapsuleComponent());
}

void AEnemyTieParasite::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AEnemyTieParasite, Host);
	DOREPLIFETIME(AEnemyTieParasite, HostStage);
}

void AEnemyTieParasite::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		GetPushable()->GetStunnedDelegate().AddUObject(this, &AEnemyTieParasite::HandleStunned);
		GetDiedDelegate().AddUObject(this, &AEnemyTieParasite::HandleDied);
		BringHost();
	}
}

namespace EnemyTieParasitePrivate
{
	/** Nothing pulls a worker down, and above the floor it has nowhere to step. No floor within its own height: stays. */
	void PutOnFloor(AOfficeWorker& Worker)
	{
		const FVector Place = Worker.GetActorLocation();
		FHitResult Floor;
		Worker.AddActorWorldOffset(FVector(0.0, 0.0, -2.0 * Worker.GetSimpleCollisionHalfHeight()), true, &Floor);
		if (!Floor.bBlockingHit)
		{
			Worker.SetActorLocation(Place);
		}
	}
}

void AEnemyTieParasite::BringHost()
{
	if (!HostClass)
	{
		return;
	}
	const double Lift = HostClass.GetDefaultObject()->GetSimpleCollisionHalfHeight() - GetSimpleCollisionHalfHeight();
	const FTransform Place(FRotator(0.0, GetActorRotation().Yaw, 0.0), GetActorLocation() + FVector(0.0, 0.0, Lift));
	SetActorEnableCollision(false); // it stands where the worker will
	AOfficeWorker* Worker = GetWorld()->SpawnActorDeferred<AOfficeWorker>(HostClass, Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Worker)
	{
		SetActorEnableCollision(true);
		return;
	}
	if (bInCircle)
	{
		Worker->GetMaterialization()->Appear();
	}
	Worker->FinishSpawning(Place);
	EnemyTieParasitePrivate::PutOnFloor(*Worker);
	LayOff = &UOfficeWorkerLayOffComponent::PutOn(*Worker, LaidOffSign);
	if (ClimbOn(*Worker))
	{
		SetHostStage(ETieHostStage::Aggressive);
	}
}

void AEnemyTieParasite::AppearInCircle()
{
	bInCircle = HostClass != nullptr;
	if (!bInCircle)
	{
		Super::AppearInCircle();
	}
}

void AEnemyTieParasite::ArriveSummoned()
{
	if (LayOff.IsValid())
	{
		LayOff->LayOffIn(SummonedTime);
	}
}

void AEnemyTieParasite::ArriveInWave(AEnemyWaveSpawner& Spawner)
{
	if (LayOff.IsValid())
	{
		Spawner.GetAllWavesClearedDelegate().AddUObject(LayOff.Get(), &UOfficeWorkerLayOffComponent::LayOff);
	}
}

AActor* AEnemyTieParasite::ChooseTarget() const
{
	AOfficeWorker* Worker = Host ? nullptr : TieHosts::FindNearest(*this, SeekRange, Skipped);
	return Worker ? Worker : Super::ChooseTarget();
}

void AEnemyTieParasite::SkipTarget(const AActor& Unreachable)
{
	if (Unreachable.IsA<AOfficeWorker>())
	{
		Skipped.RemoveAll([](const TWeakObjectPtr<const AActor>& Actor) { return !Actor.IsValid(); });
		Skipped.AddUnique(&Unreachable);
	}
}

FVector AEnemyTieParasite::GetSeatOn(const AOfficeWorker& Worker) const
{
	return (HostOffset * Worker.GetPartMesh(EOfficeWorkerSlot::Body)->GetSocketTransform(Worker.GetKit()->Neck.PortSocket)).GetLocation();
}

bool AEnemyTieParasite::ClimbOn(AOfficeWorker& Worker)
{
	UOfficeWorkerDriveComponent* Taken = Host || IsDead() ? nullptr : UOfficeWorkerDriveComponent::TakeOver(Worker);
	if (!Taken)
	{
		return false;
	}
	Drive = Taken;
	Host = &Worker;
	OnRep_Host();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_None);
	const FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, false);
	AttachToComponent(Worker.GetPartMesh(EOfficeWorkerSlot::Body), Rules, Worker.GetKit()->Neck.PortSocket);
	SetActorRelativeLocation(HostOffset.GetLocation());
	SetActorRelativeRotation(HostOffset.GetRotation());
	Worker.SetNeckGlowing(true);
	UTieHostComponent& Listening = UTieHostComponent::PutOn(Worker);
	Listening.Hurt.BindUObject(this, &AEnemyTieParasite::TakeForHost);
	Listening.Pushed.BindUObject(this, &AEnemyTieParasite::TakeForHost);
	Ears = &Listening;
	HostDamage = 0.f;
	Worker.OnEndPlay.AddUniqueDynamic(this, &AEnemyTieParasite::HandleHostGone);
	if (UOfficeWorkerLayOffComponent* Leaves = Worker.FindComponentByClass<UOfficeWorkerLayOffComponent>())
	{
		Leaves->Leaving.AddUObject(this, &AEnemyTieParasite::LoseHost);
	}
	SetHostStage(ETieHostStage::Tired);
	return true;
}

void AEnemyTieParasite::TakeForHost(const FShotDamage& Damage)
{
	if (!Host || Cast<AEnemyCharacter>(Damage.Instigator.Get()))
	{
		return;
	}
	HostDamage += Damage.GetTotal();
	if (HostDamage >= KnockOffDamage * GetDefault<UEnemyLevelSettings>()->GetHealthMultiplier(GetEnemyLevel()))
	{
		ClimbOff();
		GetPushable()->StunAtOnce();
	}
}

void AEnemyTieParasite::TakeForHost(const FPush& Push)
{
	FPush Felt;
	Felt.Direction = Push.Direction;
	Felt.Stun = Push.Stun + Push.Strength * GetDefault<UPushSettings>()->Rules.ExcessToStun;
	GetPushable()->Take(Felt);
}

void AEnemyTieParasite::HandleStunned(float)
{
	ClimbOff();
}

void AEnemyTieParasite::LetGo(AOfficeWorker& Worker)
{
	Worker.OnEndPlay.RemoveDynamic(this, &AEnemyTieParasite::HandleHostGone);
	Worker.SetNeckGlowing(false);
	Worker.SetLed(false);
	if (UOfficeWorkerLayOffComponent* Leaves = Worker.FindComponentByClass<UOfficeWorkerLayOffComponent>())
	{
		Leaves->Leaving.RemoveAll(this);
	}
	if (Ears.IsValid())
	{
		Ears->DestroyComponent();
	}
	if (Drive.IsValid())
	{
		Drive->DestroyComponent();
	}
}

void AEnemyTieParasite::ClimbOff()
{
	if (!Host)
	{
		return;
	}
	AOfficeWorker* Left = Host;
	LetGo(*Left);
	Host = nullptr;
	Skipped.Reset(); // it lands elsewhere: other ways
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	OnRep_Host();
	LandBeside(*Left);
	GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	SetHostStage(ETieHostStage::None);
}

void AEnemyTieParasite::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!HasAuthority())
	{
		return;
	}
	StageElapsed += DeltaSeconds;
	if (HostStage == ETieHostStage::Tired && StageElapsed >= TiredTime)
	{
		SetHostStage(ETieHostStage::Stimulated);
	}
	else if (HostStage == ETieHostStage::Stimulated && StageElapsed >= StimulationTime)
	{
		SetHostStage(ETieHostStage::Aggressive);
	}
	LookAround();
}

void AEnemyTieParasite::LookAround()
{
	AActor* Somebody = HostStage == ETieHostStage::Aggressive && !IsDead() ? ChooseTarget() : nullptr;
	Sting->Watch(Somebody && CanSee(*Somebody) ? Somebody : nullptr);
}

bool AEnemyTieParasite::CanSee(const AActor& Somebody) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TieParasiteSight), false, this);
	Params.AddIgnoredActor(Host);
	FHitResult Hit;
	return !GetWorld()->LineTraceSingleByChannel(Hit, Sting->GetComponentLocation(), Somebody.GetActorLocation(), ECC_Visibility, Params)
		|| Hit.GetActor() == &Somebody;
}

void AEnemyTieParasite::SetHostStage(const ETieHostStage Stage)
{
	HostStage = Stage;
	StageElapsed = 0.f;
	if (Host)
	{
		Host->SetLed(Stage == ETieHostStage::Aggressive);
	}
	OnRep_HostStage();
}

void AEnemyTieParasite::DriveHostTo(const AActor& Goal)
{
	if (Drive.IsValid() && HostStage == ETieHostStage::Aggressive)
	{
		const UEnemyTieStingAbility* Strike = UEnemyTieStingAbility::Find(*GetAbilities(), true);
		Drive->WalkTo(Goal, HostGait, Strike ? HostStopShare * Strike->Range : 0.f);
	}
}

void AEnemyTieParasite::StopHost()
{
	if (Drive.IsValid())
	{
		Drive->Stop();
	}
}

void AEnemyTieParasite::LandBeside(const AActor& Left)
{
	// Out of the worker's body, or it would be stuck in there.
	const double Apart = Left.GetSimpleCollisionRadius() + GetSimpleCollisionRadius() + 1.0;
	for (const FVector& Side : {Left.GetActorForwardVector(), Left.GetActorRightVector(), -Left.GetActorRightVector(), -Left.GetActorForwardVector()})
	{
		const FVector Beside(FVector2D(Left.GetActorLocation() + Apart * Side), GetActorLocation().Z);
		if (TeleportTo(Beside, FRotator(0.0, Side.Rotation().Yaw, 0.0)))
		{
			return;
		}
	}
}

void AEnemyTieParasite::HandleHostGone(AActor* Gone, const EEndPlayReason::Type Reason)
{
	if (Reason == EEndPlayReason::Destroyed)
	{
		LoseHost();
	}
}

void AEnemyTieParasite::LoseHost()
{
	ClimbOff();
	GetPushable()->StunAtOnce();
}

void AEnemyTieParasite::OnRep_Host()
{
	GetMaterialization()->RideIn(Host ? Host->GetMaterialization() : nullptr);
	// On every machine: on a neck it is a tie, whoever shoots at it hits the worker.
	SetActorEnableCollision(Host == nullptr);
}

void AEnemyTieParasite::EndPlay(const EEndPlayReason::Type Reason)
{
	// The worker is free again, whatever took the parasite away.
	if (HasAuthority() && Host && !Host->IsActorBeingDestroyed())
	{
		LetGo(*Host);
	}
	Super::EndPlay(Reason);
}

#if WITH_EDITOR
EDataValidationResult AEnemyTieParasite::IsDataValid(FDataValidationContext& Context) const
{
	if (SeekRange <= 0.f)
	{
		Context.AddError(INVTEXT("The parasite finds no worker: Seek Range."));
	}
	if (Sting->FollowSpeed <= 0.f)
	{
		Context.AddError(INVTEXT("The tie turns to nobody: Sting -> Follow Speed."));
	}
	if (HostClass && (!LaidOffSign || SummonedTime <= 0.f))
	{
		Context.AddError(INVTEXT("The worker it comes on never leaves: Laid Off Sign, Summoned Time."));
	}
	if (KnockOffDamage <= 0.f)
	{
		Context.AddError(INVTEXT("Any scratch of the worker knocks it off: Knock Off Damage."));
	}
	if (TiredTime <= 0.f || StimulationTime <= 0.f || !HostGait.IsSet() || HostStopShare <= 0.f)
	{
		Context.AddError(INVTEXT("The player cannot knock it off in time, or the worker does not walk: Tired Time, Stimulation Time, Host Gait, Host Stop Share."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
