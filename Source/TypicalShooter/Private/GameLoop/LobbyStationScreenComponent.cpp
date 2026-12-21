#include "GameLoop/LobbyStationScreenComponent.h"

#include "EnhancedInputSubsystems.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameLoop/LobbyStation.h"
#include "Input/GameInputDefinitions.h"
#include "Meta/MetaProgressSubsystem.h"
#include "TypicalShooter.h"
#include "UI/Slate/StationScreen.h"

namespace LobbyStationScreenPrivate
{
	constexpr int32 ZOrder = 40;
}

ULobbyStationScreenComponent::ULobbyStationScreenComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

ULobbyStationScreenComponent* ULobbyStationScreenComponent::Find(const AActor* Controller)
{
	return Controller ? Controller->FindComponentByClass<ULobbyStationScreenComponent>() : nullptr;
}

void ULobbyStationScreenComponent::Open(ALobbyStation* Station)
{
	if (!Station)
	{
		return;
	}
	Close();
	OpenedStation = Station;
	ShowScreen();
	SetDialogInput(true);
	SetComponentTickEnabled(true);
	UE_LOG(LogTypicalShooter, Log, TEXT("Opened lobby station %s"), *Station->GetName());
}

void ULobbyStationScreenComponent::Close()
{
	if (!OpenedStation.IsValid() && !Screen.IsValid())
	{
		return;
	}
	OpenedStation.Reset();
	HideScreen();
	SetDialogInput(false);
	SetComponentTickEnabled(false);
	UE_LOG(LogTypicalShooter, Log, TEXT("Closed lobby station"));
}

bool ULobbyStationScreenComponent::IsInReach() const
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	const ALobbyStation* Station = OpenedStation.Get();
	return Pawn && Station
		&& FVector::DistSquared(Pawn->GetActorLocation(), Station->GetActorLocation()) <= FMath::Square(Station->GetReach());
}

void ULobbyStationScreenComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// Out of reach, or the station is gone.
	if (!IsInReach())
	{
		Close();
	}
}

void ULobbyStationScreenComponent::ShowScreen()
{
	const ALobbyStation* Station = OpenedStation.Get();
	const UMetaProgressSubsystem* Meta = UMetaProgressSubsystem::Get(this);
	Screen = SNew(SStationScreen)
		.Title(Station->GetDisplayName())
		.Kind(Station->Kind)
		.MetaCurrency(Meta ? Meta->GetMetaCurrency() : 0);
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr; LocalPlayer && Viewport)
	{
		Viewport->AddViewportWidgetForPlayer(LocalPlayer, Screen.ToSharedRef(), LobbyStationScreenPrivate::ZOrder);
	}
}

void ULobbyStationScreenComponent::HideScreen()
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	ULocalPlayer* LocalPlayer = Controller ? Controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (Screen.IsValid() && LocalPlayer && Viewport)
	{
		Viewport->RemoveViewportWidgetForPlayer(LocalPlayer, Screen.ToSharedRef());
	}
	Screen.Reset();
}

void ULobbyStationScreenComponent::SetDialogInput(const bool bEnabled)
{
	const APlayerController* Controller = Cast<APlayerController>(GetOwner());
	UEnhancedInputLocalPlayerSubsystem* Input = Controller
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()) : nullptr;
	if (!Input)
	{
		return;
	}
	if (!DialogIMC)
	{
		DialogIMC = GameInput::LoadContext(EGameInputContext::Dialog);
	}
	if (DialogIMC && bEnabled)
	{
		Input->AddMappingContext(DialogIMC, DialogIMCPriority);
	}
	else if (DialogIMC)
	{
		Input->RemoveMappingContext(DialogIMC);
	}
}

void ULobbyStationScreenComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Close();
	Super::EndPlay(EndPlayReason);
}
