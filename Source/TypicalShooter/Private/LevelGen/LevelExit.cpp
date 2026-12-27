#include "LevelGen/LevelExit.h"

#include "TypicalShooter.h"
#include "Components/SphereComponent.h"
#include "LevelGen/LevelBiome.h"
#include "LevelGen/States/LevelObjectLamps.h"
#include "LevelGen/States/LevelStateComponent.h"
#include "Misc/DataValidation.h"
#include "Net/UnrealNetwork.h"
#include "StateIndicators/StateIndicatorMapping.h"

ALevelExit::ALevelExit()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	TileRole = ELevelTileRole::Exit;

	InteractionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("InteractionSphere"));
	InteractionSphere->SetupAttachment(RootComponent);
	InteractionSphere->SetCollisionObjectType(ECC_GameTraceChannel2);
	InteractionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractionSphere->SetCollisionResponseToChannel(ECC_GameTraceChannel2, ECR_Overlap);

	// Usable unless something is linked to it: the builder links the key card (BossArena R12).
	States = CreateDefaultSubobject<ULevelStateComponent>(TEXT("States"));
	// Broken: a run lift with no biome left to go to (RunBiomes R9).
	States->SupportedStates = TileStates::MakeStates({ETileState::Broken, ETileState::Sealed, ETileState::AwaitingPower});
}

void ALevelExit::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ALevelExit, NextParams);
	DOREPLIFETIME(ALevelExit, bWaiting);
}

void ALevelExit::BeginPlay()
{
	Super::BeginPlay();
	UpdateLamps();
	OnDestinationChanged();
	OnTileStateChanged(GetTileState(), true);
	OnWaitingChanged(bWaiting, true);
	States->GetStateChangedDelegate().AddWeakLambda(this, [this](const ULevelStateComponent*) { OnStateChanged(); });
}

void ALevelExit::OnStateChanged()
{
	UpdateLamps();
	OnTileStateChanged(GetTileState(), false);
	UE_LOG(LogTypicalShooter, Log, TEXT("%s: %s"), *GetName(), *GetInteractionName_Implementation().ToString());
}

ETileState ALevelExit::GetTileState() const
{
	return States->GetState();
}

bool ALevelExit::IsOpen() const
{
	return States->CanUse();
}

AItemsContainer* ALevelExit::GiveReward(const FLevelRewardSettings& Settings)
{
	if (!HasAuthority())
	{
		return nullptr;
	}
	const FTransform At(GetActorRotation(), GetActorTransform().TransformPosition(RewardOffset));
	return LevelRewards::SpawnContainer(*this, RewardContainerClass, At, Settings);
}

void ALevelExit::Interact_Implementation(const EInteractionType InteractionType)
{
	// Clients reach the server through the player controller (rebuild iteration).
	if (!HasAuthority())
	{
		return;
	}
	if (!IsOpen())
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s cannot be used now"), *GetName());
		return;
	}
	OnUsed();
}

bool ALevelExit::RequestUse()
{
	if (!HasAuthority() || !IsOpen())
	{
		return false;
	}
	UE_LOG(LogTypicalShooter, Log, TEXT("%s used"), *GetName());
	Used.Broadcast(this);
	return true;
}

void ALevelExit::OnUsed_Implementation()
{
	RequestUse();
}

FText ALevelExit::GetDestination(const FText& RunComplete) const
{
	if (NextParams.bEndsRun)
	{
		return RunComplete;
	}
	const FText Biome = NextParams.Biome ? NextParams.Biome->DisplayName : FText::GetEmpty();
	return NextParams.RunLevelCount > 0
		? FText::Format(RunDestinationFormat, Biome, FText::AsNumber(NextParams.RunLevelNumber), FText::AsNumber(NextParams.RunLevelCount))
		: Biome;
}

FText ALevelExit::GetInteractionName_Implementation() const
{
	const FText Destination = GetDestination(RunCompleteName);
	const FText Name = NextParams.RewardName.IsEmpty() ? Destination : FText::Format(RewardNameFormat, Destination, NextParams.RewardName);
	return States->GetState() == ETileState::AwaitingPower ? FText::Format(NeedsKeyCardNameFormat, Name) : States->AddStateTo(Name);
}

const FText& ALevelExit::GetStateSign() const
{
	switch (States->GetState())
	{
	case ETileState::Broken: return BrokenSign;
	case ETileState::Sealed: return SealedSign;
	case ETileState::AwaitingPower: return NeedsKeyCardSign;
	default: return ReadySign;
	}
}

FText ALevelExit::GetSignText() const
{
	const FText Destination = GetDestination(RunCompleteSign);
	return NextParams.RewardName.IsEmpty() ? FText::Format(SignFormat, Destination, GetStateSign())
		: FText::Format(RewardSignFormat, Destination, NextParams.RewardName, GetStateSign());
}

UTexture2D* ALevelExit::GetBiomeIcon() const
{
	return NextParams.Biome ? NextParams.Biome->Icon.Get() : nullptr;
}

void ALevelExit::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLamps();
}

void ALevelExit::SetNextParams(const FLevelParams& Params)
{
	NextParams = Params;
	OnRep_NextParams();
}

void ALevelExit::OnRep_NextParams()
{
	// Before BeginPlay: that tells it.
	if (HasActorBegunPlay())
	{
		OnDestinationChanged();
	}
}

void ALevelExit::SetWaiting(const bool bInWaiting)
{
	if (HasAuthority() && bWaiting != bInWaiting)
	{
		bWaiting = bInWaiting;
		OnRep_Waiting();
	}
}

void ALevelExit::OnRep_Waiting()
{
	UpdateLamps();
	if (HasActorBegunPlay())
	{
		OnWaitingChanged(bWaiting, false);
	}
}

void ALevelExit::UpdateLamps()
{
	LevelObjectLamps::ShowState(*this, StateIndicatorMapping::ForExit(States->GetState(), bWaiting));
}

void ALevelExit::OnDestinationChanged_Implementation()
{
}

void ALevelExit::OnTileStateChanged_Implementation(ETileState NewState, bool bInstant)
{
}

void ALevelExit::OnWaitingChanged_Implementation(bool bNowWaiting, bool bInstant)
{
}

#if WITH_EDITOR
EDataValidationResult ALevelExit::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (RewardContainerClass.IsNull())
	{
		Context.AddError(INVTEXT("An exit needs the container of a boss's reward (RewardContainerClass)."));
		return EDataValidationResult::Invalid;
	}
	for (const FText* Text : {&RunDestinationFormat, &RewardNameFormat, &NeedsKeyCardNameFormat, &RunCompleteName, &RunCompleteSign, &SignFormat, &RewardSignFormat,
		&ReadySign, &SealedSign, &NeedsKeyCardSign, &BrokenSign})
	{
		if (Text->IsEmpty())
		{
			Context.AddError(INVTEXT("An exit needs all its texts (category Exit|Texts)."));
			return EDataValidationResult::Invalid;
		}
	}
	return Result;
}
#endif
