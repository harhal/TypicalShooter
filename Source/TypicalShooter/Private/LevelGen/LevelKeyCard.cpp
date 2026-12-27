#include "LevelGen/LevelKeyCard.h"

#include "TypicalShooter.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Misc/DataValidation.h"
#include "UI/CombatHud/KeyCardStatusSubsystem.h"

ALevelKeyCard::ALevelKeyCard()
{
	PrimaryActorTick.bCanEverTick = false;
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
	States->SupportedStates = TileStates::MakeStates({ETileState::AwaitingPower});
}

void ALevelKeyCard::BeginPlay()
{
	Super::BeginPlay();
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](const ULevelStateComponent*) { ShowState(false); });
	States->GetPoweringChangedDelegate().AddWeakLambda(this, [this](const ULevelStateComponent*) { ShowState(false); });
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

ELevelKeyCardState ALevelKeyCard::GetCardState() const
{
	if (States->IsPowering())
	{
		return ELevelKeyCardState::Taken;
	}
	return States->CanUse() ? ELevelKeyCardState::Lying : ELevelKeyCardState::Absent;
}

void ALevelKeyCard::Interact_Implementation(const EInteractionType InteractionType)
{
	if (HasAuthority() && GetCardState() == ELevelKeyCardState::Lying)
	{
		UE_LOG(LogTypicalShooter, Log, TEXT("%s: taken, the exits are the team's"), *GetName());
		States->SetPowering(true);
	}
}

void ALevelKeyCard::ShowState(const bool bInstant)
{
	const ELevelKeyCardState State = GetCardState();
	if (!bInstant && State == ShownState)
	{
		return; // taken for good, whatever its source does
	}
	ShownState = State;
	InteractionSphere->SetCollisionEnabled(State == ELevelKeyCardState::Lying ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	UKeyCardStatusSubsystem* Status = UWorld::GetSubsystem<UKeyCardStatusSubsystem>(GetWorld());
	if (Status && State == ELevelKeyCardState::Taken)
	{
		Status->ReportTaken(*this);
	}
	OnCardStateChanged(State, bInstant);
}

void ALevelKeyCard::OnCardStateChanged_Implementation(const ELevelKeyCardState NewState, const bool bInstant)
{
	SetActorHiddenInGame(NewState != ELevelKeyCardState::Lying);
}

#if WITH_EDITOR
EDataValidationResult ALevelKeyCard::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (DisplayName.IsEmpty())
	{
		Context.AddError(INVTEXT("A key card needs its name in the interaction list (DisplayName)."));
		return EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
