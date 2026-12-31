#include "TypicalShooterPlayerController.h"

#include "Animation/CharacterActionAnimComponent.h"
#include "Animation/CharacterActionTags.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Input/GameInputBindings.h"
#include "Input/GameInputDefinitions.h"
#include "InventoryAccess.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "UI/InventoryUISubsystem.h"
#include "Carry/HandsComponent.h"
#include "InteractionComponent.h"
#include "Interaction/InteractionHighlight.h"
#include "ItemsContainer.h"
#include "LevelGen/States/LevelPowerLinksComponent.h"
#include "TypicalShooter.h"
#include "TypicalShooterCharacter.h"
#include "GameLoop/RunSpectatorComponent.h"
#include "GameLoop/RunOutcomeNoticeComponent.h"
#include "GameLoop/PauseMenuComponent.h"
#include "GameLoop/SurrenderComponent.h"
#include "GameLoop/GameLoopRules.h"
#include "GameLoop/LobbyStation.h"
#include "GameLoop/LobbyStationScreenComponent.h"
#include "GameLoop/ComicScreenComponent.h"
#include "GameLoop/StoryIntro.h"

ATypicalShooterPlayerController::ATypicalShooterPlayerController()
{
	PowerLinks = CreateDefaultSubobject<ULevelPowerLinksComponent>(TEXT("PowerLinks"));
	Spectator = CreateDefaultSubobject<URunSpectatorComponent>(TEXT("Spectator"));
	OutcomeNotice = CreateDefaultSubobject<URunOutcomeNoticeComponent>(TEXT("Outcome Notice"));
	Surrender = CreateDefaultSubobject<USurrenderComponent>(TEXT("Surrender"));
	PauseMenu = CreateDefaultSubobject<UPauseMenuComponent>(TEXT("Pause Menu"));
	StationScreen = CreateDefaultSubobject<ULobbyStationScreenComponent>(TEXT("Station Screen"));
	ComicScreen = CreateDefaultSubobject<UComicScreenComponent>(TEXT("Comic Screen"));
}

void ATypicalShooterPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController())
	{
		// Start in gameplay: focus the game viewport, no cursor.
		ApplyInputMode(false);
		StoryIntro::PlayInLobby(*ComicScreen);
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: no Enhanced Input subsystem (not a local player?), mapping contexts not added"), *GetName());
		return;
	}

	for (const TObjectPtr<UInputMappingContext>& Imc : DefaultIMCs)
	{
		Subsystem->AddMappingContext(Imc, 0);
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: added mapping context %s"), *GetName(), *GetNameSafe(Imc));
	}

	CreateInventoryInput();
	// Player Mappable Keys (InventoryUI R-I2): the player's saved keys apply to every game context.
	GameInputBindings::RegisterContexts(*Subsystem);
	Subsystem->AddMappingContext(GamepadIMC, 0);
}

void ATypicalShooterPlayerController::CreateInventoryInput()
{
	if (InventoryIMC)
	{
		return;
	}
	// The game's input assets (GameInput, InventoryUI R-I1). Gameplay (always on): View
	// opens the inventory, X interacts, choosing the interaction target; keyboard Tab / E live in IMC_Default. The
	// inventory context has a higher priority while open and consumes its keys.
	GamepadIMC = GameInput::LoadContext(EGameInputContext::Gameplay);
	InventoryIMC = GameInput::LoadContext(EGameInputContext::Inventory);
	InteractionSelectAction = GameInput::LoadAction(EGameInputAction::InteractionSelect);
	KeyBindingsAction = GameInput::LoadAction(EGameInputAction::KeyBindings);
	InventoryNavigateAction = GameInput::LoadAction(EGameInputAction::InventoryNavigate);
	InventoryConfirmAction = GameInput::LoadAction(EGameInputAction::InventoryConfirm);
	InventoryCancelAction = GameInput::LoadAction(EGameInputAction::InventoryCancel);
	InventorySwitchGridAction = GameInput::LoadAction(EGameInputAction::InventorySwitchGrid);
	InventoryTakeAction = GameInput::LoadAction(EGameInputAction::InventoryTake);
	InventoryTakeAllAction = GameInput::LoadAction(EGameInputAction::InventoryTakeAll);
	InventoryRotateAction = GameInput::LoadAction(EGameInputAction::InventoryRotate);
	InventoryDestroyAction = GameInput::LoadAction(EGameInputAction::InventoryDestroy);
}

UInventoryUISubsystem* ATypicalShooterPlayerController::GetInventoryUI() const
{
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	return LocalPlayer ? LocalPlayer->GetSubsystem<UInventoryUISubsystem>() : nullptr;
}

void ATypicalShooterPlayerController::UpdateNavigableContainers()
{
	UInventoryUISubsystem* UI = GetInventoryUI();
	if (!UI)
	{
		return;
	}

	// Left to right as on the inventory screen: the opened container's grid, then the pawn's.
	TArray<UObject*> Containers;
	if (bInventoryOpened)
	{
		if (UInventoryComponent* Contents = GetOpenedContainerInventory(); Contents && bContainerOpened)
		{
			Containers.Add(Contents);
		}
		if (UInventoryComponent* PawnInventory = GetPawnInventory())
		{
			Containers.Add(PawnInventory);
		}
	}
	UI->SetNavigableContainers(Containers);
}

void ATypicalShooterPlayerController::HandleInventoryNavigate(const FInputActionValue& Value)
{
	const FVector2D Direction = Value.Get<FVector2D>();
	UInventoryUISubsystem* UI = GetInventoryUI();
	if (!UI || Direction.Size() < NavigationThreshold)
	{
		bNavigationHeld = false;
		return;
	}

	// One step per press, auto-repeat while held; a new direction steps at once.
	const FVector2D Unit = Direction.GetSafeNormal();
	const FIntPoint Sector(FMath::RoundToInt32(Unit.X), FMath::RoundToInt32(Unit.Y));
	const bool bSameDirection = bNavigationHeld && Sector == NavigationSector;
	const double Now = FPlatformTime::Seconds();
	if (bSameDirection && Now < NextNavigationRepeatTime)
	{
		return;
	}

	UI->MoveCursor(Direction);
	NextNavigationRepeatTime = Now + (bSameDirection ? NavigationRepeatInterval : NavigationFirstRepeatDelay);
	bNavigationHeld = true;
	NavigationSector = Sector;
}

void ATypicalShooterPlayerController::HandleInventoryNavigateReleased()
{
	bNavigationHeld = false;
}

void ATypicalShooterPlayerController::HandleInventoryConfirm()
{
	if (UInventoryUISubsystem* UI = GetInventoryUI())
	{
		UI->ConfirmAtCursor();
	}
}

void ATypicalShooterPlayerController::HandleInventoryCancel()
{
	UInventoryUISubsystem* UI = GetInventoryUI();
	if (!UI || !UI->CancelSelection())
	{
		CloseInventory();
	}
}

void ATypicalShooterPlayerController::HandleInventoryDestroy(const FInputActionValue& Value)
{
	bDestroyHeld = Value.Get<bool>();
}

void ATypicalShooterPlayerController::UpdateDestroyHold(const float DeltaTime)
{
	UInventoryUISubsystem* UI = GetInventoryUI();
	if (UInventoryItem* Item = UI ? UI->TickDestroyHold(bDestroyHeld && bInventoryOpened, GetPawnInventory(), DeltaTime) : nullptr)
	{
		RequestDestroyItem(Item);
	}
}

void ATypicalShooterPlayerController::HandleInventorySwitchGrid(const FInputActionValue& Value)
{
	const float Step = Value.Get<float>();
	if (UInventoryUISubsystem* UI = GetInventoryUI(); UI && !FMath::IsNearlyZero(Step))
	{
		UI->SwitchCursorContainer(Step > 0.f ? 1 : -1);
	}
}

void ATypicalShooterPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!IsLocalPlayerController())
	{
		return;
	}

	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(InputComponent);
	if (PrimaryInteractAction)
	{
		EnhancedInputComponent->BindAction(PrimaryInteractAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::PrimaryInteract);
	}
	if (ToggleInventoryAction)
	{
		EnhancedInputComponent->BindAction(ToggleInventoryAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::ToggleInventory);
	}

	CreateInventoryInput();
	EnhancedInputComponent->BindAction(InventoryNavigateAction, ETriggerEvent::Triggered, this, &ATypicalShooterPlayerController::HandleInventoryNavigate);
	EnhancedInputComponent->BindAction(InventoryNavigateAction, ETriggerEvent::Completed, this, &ATypicalShooterPlayerController::HandleInventoryNavigateReleased);
	EnhancedInputComponent->BindAction(InventoryConfirmAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::HandleInventoryConfirm);
	EnhancedInputComponent->BindAction(InventoryCancelAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::HandleInventoryCancel);
	EnhancedInputComponent->BindAction(InventorySwitchGridAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::HandleInventorySwitchGrid);
	EnhancedInputComponent->BindAction(InventoryTakeAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::QuickTransferDisplayedItem);
	EnhancedInputComponent->BindAction(InventoryTakeAllAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::TakeAllFromOpenedContainer);
	EnhancedInputComponent->BindAction(InventoryRotateAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::RotateFocusedItem);
	EnhancedInputComponent->BindAction(InventoryDestroyAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::HandleInventoryDestroy);
	EnhancedInputComponent->BindAction(InventoryDestroyAction, ETriggerEvent::Completed, this, &ATypicalShooterPlayerController::HandleInventoryDestroy);
	EnhancedInputComponent->BindAction(InteractionSelectAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::HandleInteractionSelect);
	EnhancedInputComponent->BindAction(KeyBindingsAction, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::ToggleKeyBindings);
	BindDialogInput(*EnhancedInputComponent);
}

void ATypicalShooterPlayerController::BindDialogInput(UEnhancedInputComponent& Input)
{
	const TPair<EGameInputAction, void (UPauseMenuComponent::*)()> Bindings[] = {
		{EGameInputAction::PauseMenu, &UPauseMenuComponent::Toggle},
		{EGameInputAction::DialogConfirm, &UPauseMenuComponent::Confirm},
		{EGameInputAction::DialogCancel, &UPauseMenuComponent::Cancel}};
	for (const TPair<EGameInputAction, void (UPauseMenuComponent::*)()>& Binding : Bindings)
	{
		if (const UInputAction* Action = GameInput::LoadAction(Binding.Key))
		{
			Input.BindAction(Action, ETriggerEvent::Started, PauseMenu.Get(), Binding.Value);
		}
	}
	if (const UInputAction* Navigate = GameInput::LoadAction(EGameInputAction::DialogNavigate))
	{
		Input.BindAction(Navigate, ETriggerEvent::Started, this, &ATypicalShooterPlayerController::HandleDialogNavigate);
	}
	if (const UInputAction* Cancel = GameInput::LoadAction(EGameInputAction::DialogCancel))
	{
		Input.BindAction(Cancel, ETriggerEvent::Started, StationScreen.Get(), &ULobbyStationScreenComponent::Close);
	}
	ComicScreen->BindInput(Input);
}

void ATypicalShooterPlayerController::HandleDialogNavigate(const FInputActionValue& Value)
{
	if (const float Direction = Value.Get<float>(); !FMath::IsNearlyZero(Direction))
	{
		PauseMenu->Navigate(Direction > 0.f ? 1 : -1);
	}
}

bool ATypicalShooterPlayerController::IsGameInputBlocked() const
{
	return IsScreenOpen() || IsKeyBindingsOpened();
}

void ATypicalShooterPlayerController::RefreshInputMode()
{
	ApplyInputMode(bInventoryOpened);
}

bool ATypicalShooterPlayerController::IsScreenOpen() const
{
	return bInventoryOpened || StationScreen->IsOpen() || PauseMenu->IsOpen() || ComicScreen->IsOpen();
}

void ATypicalShooterPlayerController::RefreshScreens()
{
	RefreshInputMode();
	UpdateScreenOpen();
}

void ATypicalShooterPlayerController::UpdateScreenOpen()
{
	if (const bool bOpen = IsScreenOpen(); bOpen != bScreenOpen)
	{
		bScreenOpen = bOpen;
		ScreenOpenChanged.Broadcast(bOpen);
	}
}

void ATypicalShooterPlayerController::HandleInteractionSelect(const FInputActionValue& Value)
{
	const float Direction = Value.Get<float>();
	// Alive, these keys belong to the weapons (ItemUpgrades R16): the interaction target is not chosen by hand (Interaction R3).
	if (Spectator->IsSpectating() && !FMath::IsNearlyZero(Direction))
	{
		Spectator->RequestStep(Direction > 0.f ? 1 : -1);
	}
}

void ATypicalShooterPlayerController::ApplyInputMode(bool bUIVisible)
{
	// The key bindings screen keeps the cursor even when the inventory closes under it.
	bUIVisible |= IsKeyBindingsOpened() || PauseMenu->IsOpen() || StationScreen->IsOpen() || ComicScreen->IsOpen();
	if (bUIVisible)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
	SetShowMouseCursor(bUIVisible);
}

void ATypicalShooterPlayerController::ToggleInventory()
{
	if (PauseMenu->IsOpen() || ComicScreen->IsOpen())
	{
		return;
	}
	if (bInventoryOpened)
	{
		CloseInventory();
	}
	else
	{
		OpenInventory();
	}
}

void ATypicalShooterPlayerController::OpenInventory()
{
	if (bInventoryOpened || !GameLoopRules::CanOpenInventory(this))
	{
		return;
	}

	bInventoryOpened = true;
	ApplyInputMode(true);
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()); Input && InventoryIMC)
	{
		Input->AddMappingContext(InventoryIMC, InventoryIMCPriority);
	}
	UpdateNavigableContainers();
	UE_LOG(LogTypicalShooter, Log, TEXT("Opened inventory"));
	InventoryOpenedChanged.Broadcast(true);
	UpdateScreenOpen();
}

void ATypicalShooterPlayerController::CloseInventory()
{
	if (!bInventoryOpened)
	{
		return;
	}

	CloseItemsContainer();

	bInventoryOpened = false;
	ApplyInputMode(false);
	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()); Input && InventoryIMC)
	{
		Input->RemoveMappingContext(InventoryIMC);
	}
	bNavigationHeld = false;
	bDestroyHeld = false;
	UpdateNavigableContainers();
	UE_LOG(LogTypicalShooter, Log, TEXT("Closed inventory"));
	InventoryOpenedChanged.Broadcast(false);
	UpdateScreenOpen();
}

void ATypicalShooterPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	// Close the container UI when it was destroyed or the player walked away from it.
	if (bContainerOpened && !IsInInteractionRange(OpenedContainer.Get()))
	{
		CloseItemsContainer();
	}
	UpdateInteractionHighlight();
	UpdateDestroyHold(DeltaTime);
}

void ATypicalShooterPlayerController::UpdateInteractionHighlight()
{
	AActor* Target = IsLocalController() && !IsScreenOpen() ? FindInteractionTarget() : nullptr;
	if (Target != HighlightedTarget.Get())
	{
		InteractionHighlight::Apply(HighlightedTarget.Get(), false);
		InteractionHighlight::Apply(Target, true);
		HighlightedTarget = Target;
	}
	PowerLinks->ShowLinksOf(Target);
}

void ATypicalShooterPlayerController::PrimaryInteract_Implementation()
{
	if (PauseMenu->IsOpen() || ComicScreen->IsOpen())
	{
		return;
	}
	if (StationScreen->IsOpen())
	{
		StationScreen->Close();
		return;
	}
	AActor* Target = FindInteractionTarget();
	if (bContainerOpened || (!UHandsComponent::CanUse(GetPawn(), Target) && UHandsComponent::RequestPutDown(GetPawn())))
	{
		return;
	}

	if (!Target)
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("PrimaryInteract: nothing to interact with"));
		return;
	}

	IPlayerInteractive::Execute_Interact(Target, IPlayerInteractive::Execute_GetInteractionType(Target));
	UHandsComponent::UseOn(GetPawn(), Target);
	PlayInteractAction();
	if (!HasAuthority() && !Target->IsA<AItemsContainer>())
	{
		ServerInteract(Target);
	}

	if (AItemsContainer* Container = Cast<AItemsContainer>(Target))
	{
		OpenInventory();
		OpenedContainer = Container;
		bContainerOpened = true;
		ServerOpenContainer(Container);
		UpdateNavigableContainers();
		UE_LOG(LogTypicalShooter, Log, TEXT("Opened items container %s"), *Container->GetName());
		OpenedItemsContainerChanged.Broadcast(Container);
	}
	else if (ALobbyStation* Station = Cast<ALobbyStation>(Target))
	{
		StationScreen->Open(Station);
	}
}

void ATypicalShooterPlayerController::ServerOpenContainer_Implementation(AItemsContainer* Container)
{
	if (Container && Container->CanBeAccessedBy(GetPawn()))
	{
		Container->OpenFor(*this);
	}
}

void ATypicalShooterPlayerController::HandleContainerContentsArrived(const AItemsContainer& Container)
{
	if (bContainerOpened && OpenedContainer.Get() == &Container)
	{
		UpdateNavigableContainers();
		OpenedItemsContainerChanged.Broadcast(OpenedContainer.Get());
	}
}

void ATypicalShooterPlayerController::ServerInteract_Implementation(AActor* Target)
{
	// A container is opened by its player's own screen; its contents have their own requests.
	if (IsInInteractionRange(Target) && Target->Implements<UPlayerInteractive>() && !Target->IsA<AItemsContainer>() && UHandsComponent::CanUse(GetPawn(), Target))
	{
		IPlayerInteractive::Execute_Interact(Target, IPlayerInteractive::Execute_GetInteractionType(Target));
		UHandsComponent::UseOn(GetPawn(), Target);
	}
}

void ATypicalShooterPlayerController::PlayInteractAction() const
{
	const APawn* ControlledPawn = GetPawn();
	if (UCharacterActionAnimComponent* Actions = ControlledPawn ? ControlledPawn->FindComponentByClass<UCharacterActionAnimComponent>() : nullptr)
	{
		Actions->PlayLocalAction(CharacterActionTags::Action_Interact);
	}
}

void ATypicalShooterPlayerController::CloseItemsContainer()
{
	if (!bContainerOpened)
	{
		return;
	}

	bContainerOpened = false;
	OpenedContainer.Reset();
	UpdateNavigableContainers();
	UE_LOG(LogTypicalShooter, Log, TEXT("Closed items container"));
	OpenedItemsContainerChanged.Broadcast(nullptr);
}

AActor* ATypicalShooterPlayerController::FindInteractionTarget() const
{
	const ATypicalShooterCharacter* ShooterCharacter = Cast<ATypicalShooterCharacter>(GetPawn());
	UInteractionComponent* Interaction = ShooterCharacter ? ShooterCharacter->GetInteractionComponent() : nullptr;
	return Interaction ? Interaction->GetSelectedCandidate() : nullptr;
}

bool ATypicalShooterPlayerController::IsInInteractionRange(const AActor* Actor) const
{
	if (!IsValid(Actor))
	{
		return false;
	}

	const ATypicalShooterCharacter* ShooterCharacter = Cast<ATypicalShooterCharacter>(GetPawn());
	UInteractionComponent* Interaction = ShooterCharacter ? ShooterCharacter->GetInteractionComponent() : nullptr;
	if (!Interaction)
	{
		return false;
	}

	TArray<AActor*> Overlaps;
	Interaction->GetOverlapActors(Overlaps);
	return Overlaps.Contains(Actor);
}

void ATypicalShooterPlayerController::RequestTransferItem(UInventoryComponent* Source, UInventoryItem* Item, UInventoryComponent* Target, const FHhAxialCoord& Location)
{
	// On the server (standalone / listen host) this runs immediately.
	ServerTransferItem(Source, Item, Target, Location);
}

void ATypicalShooterPlayerController::ServerTransferItem_Implementation(UInventoryComponent* Source, UInventoryItem* Item, UInventoryComponent* Target, FHhAxialCoord Location)
{
	if (!InventoryAccess::IsAllowed(*this, Source) || !InventoryAccess::IsAllowed(*this, Target))
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: rejected item transfer %s -> %s (inventory not accessible)"),
			*GetName(), *GetNameSafe(Source ? Source->GetOwner() : nullptr), *GetNameSafe(Target ? Target->GetOwner() : nullptr));
		return;
	}

	if (!Source->TransferItem(Item, Target, Location))
	{
		UE_LOG(LogTypicalShooter, Verbose, TEXT("%s: item transfer %s -> %s refused by the inventory"),
			*GetName(), *GetNameSafe(Source->GetOwner()), *GetNameSafe(Target->GetOwner()));
	}
}

UInventoryComponent* ATypicalShooterPlayerController::GetOpenedContainerInventory() const
{
	const AItemsContainer* Container = GetOpenedItemsContainer();
	return Container ? Container->GetInventoryFor(this) : nullptr;
}

UInventoryComponent* ATypicalShooterPlayerController::GetPawnInventory() const
{
	const APawn* ControlledPawn = GetPawn();
	return ControlledPawn ? ControlledPawn->FindComponentByClass<UInventoryComponent>() : nullptr;
}

void ATypicalShooterPlayerController::TakeSelectedItem()
{
	const UInventoryUISubsystem* UI = GetInventoryUI();
	TakeItem(UI ? UI->GetSelectedItem() : nullptr);
}

void ATypicalShooterPlayerController::QuickTransferDisplayedItem()
{
	if (!bContainerOpened)
	{
		PrimaryInteract();
		return;
	}
	if (UInventoryUISubsystem* UI = GetInventoryUI())
	{
		UI->QuickTransfer(UI->GetDisplayedItem());
	}
}

void ATypicalShooterPlayerController::RequestDestroyItem(UInventoryItem* Item)
{
	// On the server (standalone / listen host) this runs immediately.
	ServerDestroyItem(Item);
}

void ATypicalShooterPlayerController::ServerDestroyItem_Implementation(UInventoryItem* Item)
{
	UInventoryComponent* Inventory = GetPawnInventory();
	if (!Inventory || !Inventory->DestroyItem(Item))
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: rejected destroying %s (not in the pawn's inventory)"), *GetName(), *GetNameSafe(Item));
	}
}

void ATypicalShooterPlayerController::TakeItem(UInventoryItem* Item)
{
	UInventoryComponent* Contents = GetOpenedContainerInventory();
	if (Contents && Item && Item->GetOuter() == Contents)
	{
		ServerTakeItems(Contents, { Item });
	}
}

void ATypicalShooterPlayerController::TakeAllFromOpenedContainer()
{
	if (UInventoryComponent* Contents = GetOpenedContainerInventory())
	{
		ServerTakeItems(Contents, {});
	}
}

void ATypicalShooterPlayerController::ServerTakeItems_Implementation(UInventoryComponent* Source, const TArray<UInventoryItem*>& Items)
{
	UInventoryComponent* Target = GetPawnInventory();
	if (!Target || !InventoryAccess::IsAllowed(*this, Source))
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: rejected taking items from %s"), *GetName(), *GetNameSafe(Source ? Source->GetOwner() : nullptr));
		return;
	}

	TArray<UInventoryItem*> ToTake = Items;
	if (ToTake.IsEmpty())
	{
		for (const TPair<UInventoryItem*, FHhAxialCoord>& Placed : Source->GetPlacedItems())
		{
			ToTake.Add(Placed.Key);
		}
	}

	// One layout event per inventory for the whole take.
	UInventoryComponent::FScopedLayoutBatch SourceBatch(Source);
	UInventoryComponent::FScopedLayoutBatch TargetBatch(Target);
	for (UInventoryItem* Item : ToTake)
	{
		// What does not fit stays; the next one may still find a stack with room.
		Source->TransferItemToFreeLocation(Item, Target);
	}
}

void ATypicalShooterPlayerController::RequestRotateItem(UInventoryComponent* Inventory, UInventoryItem* Item, const int32 Steps)
{
	// On the server (standalone / listen host) this runs immediately.
	ServerRotateItem(Inventory, Item, Steps);
}

void ATypicalShooterPlayerController::ServerRotateItem_Implementation(UInventoryComponent* Inventory, UInventoryItem* Item, const int32 Steps)
{
	if (!InventoryAccess::IsAllowed(*this, Inventory))
	{
		UE_LOG(LogTypicalShooter, Warning, TEXT("%s: rejected item rotation in %s (inventory not accessible)"),
			*GetName(), *GetNameSafe(Inventory ? Inventory->GetOwner() : nullptr));
		return;
	}
	Inventory->RotateItem(Item, Steps);
}

void ATypicalShooterPlayerController::RotateFocusedItem()
{
	const UInventoryUISubsystem* UI = GetInventoryUI();
	UInventoryItem* Item = UI ? UI->GetDisplayedItem() : nullptr;
	if (UInventoryComponent* Inventory = Item ? Item->GetTypedOuter<UInventoryComponent>() : nullptr)
	{
		RequestRotateItem(Inventory, Item);
	}
}
