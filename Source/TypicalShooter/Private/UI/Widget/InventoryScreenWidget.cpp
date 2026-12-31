#include "UI/Widget/InventoryScreenWidget.h"

#include "Engine/LocalPlayer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "Interaction/InteractionKeyHint.h"
#include "InventoryComponent.h"
#include "InventoryItem.h"
#include "ItemsContainer.h"
#include "Meta/InventoryAreasComponent.h"
#include "TypicalShooterPlayerController.h"
#include "UI/CharacterSheet/CharacterPreviewComponent.h"
#include "UI/CharacterSheet/CharacterStats_Presenter.h"
#include "UI/InventoryUISettings.h"
#include "UI/Slate/CharacterStatsPanel.h"
#include "UI/Slate/InventoryAreaButtons.h"
#include "UI/Slate/InventoryGrid.h"
#include "UI/Slate/InventoryKeyHintsLine.h"
#include "UI/Slate/InventoryScreen.h"
#include "UI/Style/HudStyle.h"
#include "UI/Widget/InventoryGridWidget.h"
#include "UI/Widget/InventoryItemInfoWidget.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

UInventoryScreenWidget::UInventoryScreenWidget()
{
	SetVisibilityInternal(ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UInventoryScreenWidget::RebuildWidget()
{
	MakeParts();
	SAssignNew(Screen, SInventoryScreen)
		.GridRadius_UObject(this, &UInventoryScreenWidget::GetShownGridRadius)
		.ContainerShown_UObject(this, &UInventoryScreenWidget::IsContainerShown)
		.Grid()[MakeGridPart()]
		.Item()[ItemInfo->TakeWidget()]
		.Character()[MakeCharacterPart()]
		.Container()[MakeContainerPart()]
		.Stats()[StatsPanel.ToSharedRef()]
		.TakeAll()[MakeTakeAllPart()]
		.Hints()[SAssignNew(KeyHints, SInventoryKeyHintsLine)];
	RefreshKeyHints();
	FollowOwningPawn();
	return Screen.ToSharedRef();
}

void UInventoryScreenWidget::MakeParts()
{
	const UInventoryUISettings& Settings = UInventoryUISettings::Get();
	// Siblings in the HUD's widget tree: that is where widgets get their owning player from.
	PlayerGrid = NewObject<UInventoryGridWidget>(GetOuter(), NAME_None, RF_Transient);
	PlayerGrid->bShowOwningPawnInventory = true;
	PlayerGrid->bFitToSize = true;
	PlayerGrid->HexSize = Settings.MaxPlayerHexSize;
	PlayerGrid->PreviewGridRadius = PreviewGridRadius;
	ContainerGrid = NewObject<UInventoryGridWidget>(GetOuter(), NAME_None, RF_Transient);
	ContainerGrid->bShowOpenedContainer = true;
	ContainerGrid->bFitToSize = true;
	ContainerGrid->HexSize = Settings.MaxContainerHexSize;
	ItemInfo = NewObject<UInventoryItemInfoWidget>(GetOuter(), NAME_None, RF_Transient);
	ItemInfo->IconSize = Settings.ItemIconSize;
	ItemInfo->InfoWidth = Settings.ItemInfoWidth;
	ItemInfo->Compact.BindUObject(this, &UInventoryScreenWidget::IsContainerShown);

	SAssignNew(StatsPanel, SCharacterStatsPanel);
	StatsPresenter = NewObject<UCharacterStats_Presenter>(this);
	StatsPresenter->SetView(StatsPanel);

	ButtonStyle = HudStyle::ButtonStyle(EHudColor::Frame);
}

TSharedRef<SWidget> UInventoryScreenWidget::MakeGridPart()
{
	const TSharedRef<SWidget> GridWidget = PlayerGrid->TakeWidget();
#if UE_BUILD_SHIPPING
	return GridWidget;
#else
	const TWeakPtr<SInventoryGrid> Grid = PlayerGrid->GetSlateGrid();
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			GridWidget
		]
		+ SOverlay::Slot()
		[
			SAssignNew(AreaButtons, SInventoryAreaButtons)
			.HexSize_Lambda([Grid]() { return Grid.IsValid() ? Grid.Pin()->GetHexSize() : 0.f; })
			.OnPressed_Lambda([WeakThis = TWeakObjectPtr<UInventoryScreenWidget>(this)](const int32 Area)
			{
				const APlayerController* Player = WeakThis.IsValid() ? WeakThis->GetOwningPlayer() : nullptr;
				if (UInventoryAreasComponent* Areas = Player ? UInventoryAreasComponent::Find(Player->GetPawn()) : nullptr)
				{
					Areas->RequestOpen(Area);
				}
			})
		];
#endif
}

TSharedRef<SWidget> UInventoryScreenWidget::MakeContainerPart()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text_UObject(this, &UInventoryScreenWidget::GetContainerName)
			.Font(HudStyle::Font(EHudFont::Heading))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Text))
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			ContainerGrid->TakeWidget()
		];
}

TSharedRef<SWidget> UInventoryScreenWidget::MakeTakeAllPart()
{
	// Not focusable: a focused button makes Slate spend Tab / arrows / Enter on navigation (R-S10).
	return SNew(SButton)
		.ButtonStyle(&ButtonStyle)
		.IsFocusable(false)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.OnClicked_Lambda([WeakThis = TWeakObjectPtr<UInventoryScreenWidget>(this)]()
		{
			if (ATypicalShooterPlayerController* Controller = WeakThis.IsValid() ? WeakThis->GetShooterController() : nullptr)
			{
				Controller->TakeAllFromOpenedContainer();
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(UInventoryUISettings::Get().TakeAllText)
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
		];
}

TSharedRef<SWidget> UInventoryScreenWidget::MakeCharacterPart()
{
	PreviewFrame = HudStyle::FrameBrush(EHudColor::Frame);
	PreviewBrush.ImageSize = FVector2D(UInventoryUISettings::Get().PreviewPixels);
	return SNew(SScaleBox)
		.Stretch(EStretch::ScaleToFit)
		.Visibility_Lambda([WeakThis = TWeakObjectPtr<UInventoryScreenWidget>(this)]()
		{
			return WeakThis.IsValid() && WeakThis->Preview.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			SNew(SBorder)
			.BorderImage(&PreviewFrame)
			.Padding(HudStyle::Space(EHudSpace::Line))
			[
				SNew(SImage)
				.Image(&PreviewBrush)
			]
		];
}

void UInventoryScreenWidget::ReleaseSlateResources(const bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ClosePreview();
	StopFollowingKeys();
	for (UWidget* Part : TArray<UWidget*>{PlayerGrid, ContainerGrid, ItemInfo})
	{
		if (Part)
		{
			Part->ReleaseSlateResources(bReleaseChildren);
		}
	}
	Screen.Reset();
	StatsPanel.Reset();
	KeyHints.Reset();
	AreaButtons.Reset();
}

void UInventoryScreenWidget::HandlePawnChanged(APawn* Pawn)
{
	StatsPresenter->SetModel(FindModel(Pawn, UCharacterStats_Model::StaticClass()));
	if (AreaButtons.IsValid())
	{
		AreaButtons->SetInventory(Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr);
	}
	if (Preview.IsValid())
	{
		ClosePreview();
		OpenPreview();
	}
}

void UInventoryScreenWidget::HandleInventoryOpened(const bool bOpened)
{
	SetVisibility(bOpened ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	ClosePreview();
	StopFollowingKeys();
	if (bOpened)
	{
		OpenPreview();
		FollowKeys();
	}
}

void UInventoryScreenWidget::FollowKeys()
{
	if (UInputDeviceSubsystem* Devices = UInputDeviceSubsystem::Get())
	{
		DeviceChangedHandle = Devices->OnInputHardwareDeviceChangedNative.AddWeakLambda(this, [this](FPlatformUserId, FInputDeviceId) { RefreshKeyHints(); });
	}
	if (ATypicalShooterPlayerController* Controller = GetShooterController())
	{
		ContainerChangedHandle = Controller->GetOpenedItemsContainerChangedDelegate().AddWeakLambda(this, [this](AItemsContainer*) { RefreshKeyHints(); });
	}
	if (UEnhancedInputUserSettings* Settings = GetInputSettings())
	{
		Settings->OnSettingsChanged.AddUniqueDynamic(this, &UInventoryScreenWidget::HandleBindingsChanged);
	}
	RefreshKeyHints();
}

void UInventoryScreenWidget::StopFollowingKeys()
{
	if (UInputDeviceSubsystem* Devices = UInputDeviceSubsystem::Get())
	{
		Devices->OnInputHardwareDeviceChangedNative.Remove(DeviceChangedHandle);
	}
	if (ATypicalShooterPlayerController* Controller = GetShooterController())
	{
		Controller->GetOpenedItemsContainerChangedDelegate().Remove(ContainerChangedHandle);
	}
	if (UEnhancedInputUserSettings* Settings = GetInputSettings())
	{
		Settings->OnSettingsChanged.RemoveDynamic(this, &UInventoryScreenWidget::HandleBindingsChanged);
	}
	DeviceChangedHandle.Reset();
	ContainerChangedHandle.Reset();
}

void UInventoryScreenWidget::RefreshKeyHints()
{
	if (KeyHints.IsValid())
	{
		KeyHints->SetHints(InventoryKeyHints::Make(InteractionKeyHint::LastUsedDevice(GetOwningPlayer()), IsContainerShown(), GetInputSettings()));
	}
}

UEnhancedInputUserSettings* UInventoryScreenWidget::GetInputSettings() const
{
	const APlayerController* Player = GetOwningPlayer();
	const UEnhancedInputLocalPlayerSubsystem* Input = Player ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()) : nullptr;
	return Input ? Input->GetUserSettings() : nullptr;
}

void UInventoryScreenWidget::HandleBindingsChanged(UEnhancedInputUserSettings* Settings)
{
	RefreshKeyHints();
}

void UInventoryScreenWidget::OpenPreview()
{
	const APlayerController* Player = GetOwningPlayer();
	if (ACharacter* Character = Player ? Player->GetPawn<ACharacter>() : nullptr)
	{
		Preview = UCharacterPreviewComponent::Open(*Character, UInventoryUISettings::Get().PreviewPixels);
		PreviewBrush.SetResourceObject(Preview->TextureTarget);
	}
}

void UInventoryScreenWidget::ClosePreview()
{
	if (Preview.IsValid())
	{
		Preview->Close();
	}
	Preview.Reset();
	PreviewBrush.SetResourceObject(nullptr);
}

ATypicalShooterPlayerController* UInventoryScreenWidget::GetShooterController() const
{
	return Cast<ATypicalShooterPlayerController>(GetOwningPlayer());
}

AItemsContainer* UInventoryScreenWidget::GetOpenedContainer() const
{
	const ATypicalShooterPlayerController* Controller = GetShooterController();
	return Controller ? Controller->GetOpenedItemsContainer() : nullptr;
}

int32 UInventoryScreenWidget::GetShownGridRadius() const
{
	const TSharedPtr<SInventoryGrid> Grid = PlayerGrid ? PlayerGrid->GetSlateGrid() : nullptr;
	return Grid.IsValid() ? Grid->GetShownRadius() : PreviewGridRadius;
}

FText UInventoryScreenWidget::GetContainerName() const
{
	// A container with a caption (shop offers) has its title there.
	const TSharedPtr<SInventoryGrid> Grid = ContainerGrid ? ContainerGrid->GetSlateGrid() : nullptr;
	AItemsContainer* Container = GetOpenedContainer();
	return Container && Grid.IsValid() && Grid->GetCaption().IsEmpty() ? IPlayerInteractive::Execute_GetInteractionName(Container) : FText::GetEmpty();
}
