#include "LevelGen/LevelKeyCard.h"

#include "TypicalShooter.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Enemies/KeyCardMountComponent.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Materialization/MaterializationComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "Scrap/ScrapPile.h"
#include "Scrap/ScrapPileSubsystem.h"
#include "TimerManager.h"
#include "UI/CombatHud/KeyCardStatusSubsystem.h"

ALevelKeyCard::ALevelKeyCard()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	// The HUD of a player far away shows it too.
	bAlwaysRelevant = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetCollisionObjectType(ECC_GameTraceChannel2);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
}

void ALevelKeyCard::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelKeyCard, Place);
}

void ALevelKeyCard::BeginPlay()
{
	Super::BeginPlay();
	FollowAppearance();
	ShowState(true);
}

void ALevelKeyCard::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UKeyCardStatusSubsystem* Status = UWorld::GetSubsystem<UKeyCardStatusSubsystem>(GetWorld()))
	{
		Status->Forget(*this);
	}
	Super::EndPlay(Reason);
}

void ALevelKeyCard::HangOn(UKeyCardMountComponent& InMount, FKeyCardArena InArena)
{
	Mount = &InMount;
	Arena = MoveTemp(InArena);
	AttachToComponent(&InMount, FAttachmentTransformRules::SnapToTargetIncludingScale);
	InMount.GetLetGoDelegate().AddUObject(this, &ALevelKeyCard::HandleLetGo);
	FollowAppearance();
	RefreshVisibility();
}

void ALevelKeyCard::HandleLetGo()
{
	if (!Mount.IsValid() || IsTaken())
	{
		return;
	}
	if (Place.State == ELevelKeyCardState::OnBoss || !KeyCardLanding::IsClear(Landing, Place.Floor, FindHeaps()))
	{
		Fall(FindFloor(), Mount->GetOwner()->GetActorRotation().Yaw);
	}
}

TArray<FVector> ALevelKeyCard::FindHeaps() const
{
	TArray<FVector> Heaps = Mount->FindRemainsPlaces();
	if (const UScrapPileSubsystem* Piles = GetWorld()->GetSubsystem<UScrapPileSubsystem>())
	{
		for (const AScrapPile* Pile : Piles->GetPiles())
		{
			Heaps.Add(Pile->GetActorLocation());
		}
	}
	return Heaps;
}

FVector ALevelKeyCard::FindFloor() const
{
	return KeyCardLanding::Find(*GetWorld(), Arena, Landing, Mount->GetOwner()->GetActorLocation(), Mount->GetFallPlace(), FindHeaps());
}

void ALevelKeyCard::Fall(const FVector& Floor, const double Yaw)
{
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: falls to %s"), *GetName(), *Floor.ToCompactString());
	SetPlace({ELevelKeyCardState::Falling, Floor, static_cast<float>(FRotator::NormalizeAxis(Yaw))});
	if (FallTime > 0.f)
	{
		GetWorldTimerManager().SetTimer(LandTimer, this, &ALevelKeyCard::Land, FallTime);
	}
	else
	{
		Land();
	}
}

void ALevelKeyCard::Land()
{
	if (Place.State == ELevelKeyCardState::Falling)
	{
		SetPlace({ELevelKeyCardState::Lying, Place.Floor, Place.Yaw});
	}
}

void ALevelKeyCard::Interact_Implementation(const EInteractionType InteractionType)
{
	if (HasAuthority() && Place.State == ELevelKeyCardState::Lying)
	{
		Take();
	}
}

void ALevelKeyCard::Take()
{
	if (!IsTaken())
	{
		UE_LOG(LogTypicalShooter, Log, TEXT("%s: taken, the exits are the team's"), *GetName());
		SetPlace({ELevelKeyCardState::Taken, Place.Floor, Place.Yaw});
		States->SetPowering(true);
	}
}

void ALevelKeyCard::SetPlace(const FLevelKeyCardPlace& InPlace)
{
	Place = InPlace;
	if (HasActorBegunPlay())
	{
		ShowState(false);
	}
	ForceNetUpdate();
}

void ALevelKeyCard::OnRep_Place()
{
	// Before BeginPlay: that shows it.
	if (HasActorBegunPlay())
	{
		ShowState(false);
	}
}

void ALevelKeyCard::OnRep_AttachmentReplication()
{
	// The boss may come to this machine after his card. Once it came off its place says where it is.
	if (Place.State == ELevelKeyCardState::OnBoss)
	{
		Super::OnRep_AttachmentReplication();
		FollowAppearance();
	}
	RefreshVisibility();
}

void ALevelKeyCard::ShowState(const bool bInstant)
{
	if (Place.State == ELevelKeyCardState::Falling && !bInstant)
	{
		StartFall();
	}
	else if (Place.State != ELevelKeyCardState::OnBoss)
	{
		SetActorTickEnabled(false);
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetActorTransform(GetLyingTransform());
	}
	InteractionSphere->SetCollisionEnabled(Place.State == ELevelKeyCardState::Lying ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	UKeyCardStatusSubsystem* Status = UWorld::GetSubsystem<UKeyCardStatusSubsystem>(GetWorld());
	if (Status && IsTaken())
	{
		Status->ReportTaken(*this);
	}
	RefreshVisibility();
	OnCardStateChanged(Place.State, bInstant);
}

void ALevelKeyCard::OnCardStateChanged_Implementation(ELevelKeyCardState NewState, bool bInstant)
{
}

void ALevelKeyCard::StartFall()
{
	// Not seen on its boss, as far as this machine knows: it has nowhere to fall from.
	const bool bSeen = !IsHidden();
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	FallsFrom = bSeen ? GetActorTransform() : GetLyingTransform();
	FallElapsed = 0.f;
	SetActorTickEnabled(true);
}

void ALevelKeyCard::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FallElapsed += DeltaSeconds;
	const float Share = FallTime > 0.f ? FMath::Min(FallElapsed / FallTime, 1.f) : 1.f;
	FTransform Now;
	Now.Blend(FallsFrom, GetLyingTransform(), Share);
	Now.AddToTranslation(FMath::Sin(UE_PI * Share) * FallArc * FVector::UpVector);
	Now.SetRotation(Now.GetRotation() * FQuat(FVector::RightVector, UE_TWO_PI * FallTurns * Share));
	SetActorTransform(Now);
	SetActorTickEnabled(Share < 1.f);
}

FTransform ALevelKeyCard::GetLyingTransform() const
{
	return LyingPose * FTransform(FRotator(0.0, Place.Yaw, 0.0), Place.Floor);
}

void ALevelKeyCard::FollowAppearance()
{
	const AActor* Boss = GetAttachParentActor();
	if (UMaterializationComponent* Circle = Boss ? Boss->FindComponentByClass<UMaterializationComponent>() : nullptr)
	{
		Circle->OnStarted.AddUniqueDynamic(this, &ALevelKeyCard::HandleBossStartsToAppear);
		Circle->OnDone.AddUniqueDynamic(this, &ALevelKeyCard::HandleBossAppeared);
	}
}

void ALevelKeyCard::HandleBossStartsToAppear(const EMaterializationPass Pass, const float Elapsed)
{
	RefreshVisibility();
}

void ALevelKeyCard::HandleBossAppeared(const EMaterializationPass Pass)
{
	RefreshVisibility();
}

void ALevelKeyCard::RefreshVisibility()
{
	const AActor* Boss = GetAttachParentActor();
	const UMaterializationComponent* Circle = Boss ? Boss->FindComponentByClass<UMaterializationComponent>() : nullptr;
	const bool bOnBody = Boss && (!Circle || Circle->GetPass() == EMaterializationPass::None);
	SetActorHiddenInGame(IsTaken() || (Place.State == ELevelKeyCardState::OnBoss && !bOnBody));
}

#if WITH_EDITOR
EDataValidationResult ALevelKeyCard::IsDataValid(FDataValidationContext& Context) const
{
	if (DisplayName.IsEmpty())
	{
		Context.AddError(INVTEXT("A key card needs its name in the interaction list (DisplayName)."));
	}
	if (Landing.Room <= 0.f || Landing.StepHeight <= 0.f || Landing.FloorReach <= 0.f || Landing.ClearOfRemains <= 0.f || Landing.CircleStep <= 0.f)
	{
		Context.AddError(INVTEXT("A key card needs to know where it can lie: Landing -> Room, Step Height, Floor Reach, Clear Of Remains, Circle Step."));
	}
	return CombineDataValidationResults(Super::IsDataValid(Context), Context.GetNumErrors() > 0 ? EDataValidationResult::Invalid : EDataValidationResult::Valid);
}
#endif
