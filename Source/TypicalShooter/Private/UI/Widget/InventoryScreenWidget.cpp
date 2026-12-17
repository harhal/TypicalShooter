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
#include "TypicalShooterPlayerController.h"
#include "UI/CharacterSheet/CharacterPreviewComponent.h"
#include "UI/CharacterSheet/CharacterStats_Presenter.h"
#include "UI/Slate/CharacterStatsPanel.h"
#include "UI/Slate/DestroyZone.h"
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
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "InventoryScreen"

namespace InventoryScreenWidget
{
	/** About a third of the panel: the picture is pixelated like the rest of the HUD. */
	const FIntPoint PreviewSize(112, 152);
	constexpr float MaxPlayerHexSize = 120.f;
	constexpr float MaxContainerHexSize = 60.f;
	constexpr float ItemIconSize = 96.f;
	constexpr float ItemInfoWidth = 300.f;
}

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
		.Grid()[PlayerGrid->TakeWidget()]
		.Item()[ItemInfo->TakeWidget()]
		.Character()[MakeCharacterPart()]
		.Container()[MakeContainerPart()]
		.Stats()[StatsPanel.ToSharedRef()]
		.TakeAll()[MakeTakeAllPart()]
		.Destroy()[DestroyZone.ToSharedRef()]
		.Hints()[SAssignNew(KeyHints, SInventoryKeyHintsLine)];
	RefreshKeyHints();
	FollowOwningPawn();
	return Screen.ToSharedRef();
}

void UInventoryScreenWidget::MakeParts()
{
	using namespace InventoryScreenWidget;
	// Siblings in the HUD's widget tree: that is where widgets get their owning player from.
	PlayerGrid = NewObject<UInventoryGridWidget>(GetOuter(), NAME_None, RF_Transient);
	PlayerGrid->bShowOwningPawnInventory = true;
	PlayerGrid->bFitToSize = true;
	PlayerGrid->HexSize = MaxPlayerHexSize;
	PlayerGrid->PreviewGridRadius = PreviewGridRadius;
	ContainerGrid = NewObject<UInventoryGridWidget>(GetOuter(), NAME_None, RF_Transient);
	ContainerGrid->bShowOpenedContainer = true;
	ContainerGrid->bFitToSize = true;
	ContainerGrid->HexSize = MaxContainerHexSize;
	ItemInfo = NewObject<UInventoryItemInfoWidget>(GetOuter(), NAME_None, RF_Transient);
	ItemInfo->IconSize = ItemIconSize;
	ItemInfo->InfoWidth = ItemInfoWidth;

	SAssignNew(StatsPanel, SCharacterStatsPanel);
	StatsPresenter = NewObject<UCharacterStats_Presenter>(this);
	StatsPresenter->SetView(StatsPanel);

	DestroyBrush = HudStyle::FrameBrush(EHudColor::Text);
	DestroyBrush.TintColor = FLinearColor::White;
	SAssignNew(DestroyZone, SDestroyZone)
		.FrameBrush(&DestroyBrush)
		.CanDestroy_UObject(this, &UInventoryScreenWidget::CanDestroyItem)
		.OnItemDropped_UObject(this, &UInventoryScreenWidget::DestroyItem);
	ButtonStyle = HudStyle::ButtonStyle(EHudColor::Frame);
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
			.Text(LOCTEXT("TakeAll", "Take all"))
			.Font(HudStyle::Font(EHudFont::Body))
			.ColorAndOpacity(HudStyle::Color(EHudColor::Interactive))
		];
}

TSharedRef<SWidget> UInventoryScreenWidget::MakeCharacterPart()
{
	PreviewFrame = HudStyle::FrameBrush(EHudColor::Frame);
	PreviewBrush.ImageSize = FVector2D(InventoryScreenWidget::PreviewSize);
	return SNew(SScaleBox)
		.Stretch(EStretch::ScaleToFit)
		.Visibility_Lambda([WeakThis = TWeakObjectPtr<UInventoryScreenWidget>(this)]()
		{
			return WeakThis.IsValid() && WeakThis->Preview.IsValid() ? EVisibility::HitTestInvisible : EVisibility::Collapsed;
		})
		[
			SNew(SBorder)
			.BorderImage(&PreviewFrame)
			.Padding(2.f)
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
	DestroyZone.Reset();
	StatsPanel.Reset();
	KeyHints.Reset();
}

void UInventoryScreenWidget::HandlePawnChanged(APawn* Pawn)
{
	StatsPresenter->SetModel(FindModel(Pawn, UCharacterStats_Model::StaticClass()));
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
		Preview = UCharacterPreviewComponent::Open(*Character, InventoryScreenWidget::PreviewSize);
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

bool UInventoryScreenWidget::CanDestroyItem(const UInventoryItem* Item) const
{
	const APlayerController* Player = GetOwningPlayer();
	const APawn* Pawn = Player ? Player->GetPawn() : nullptr;
	const UInventoryComponent* Inventory = Pawn ? Pawn->FindComponentByClass<UInventoryComponent>() : nullptr;
	return Inventory && Inventory->GetPlacedItems().ContainsByPredicate([Item](const TPair<UInventoryItem*, FHhAxialCoord>& Placed) { return Placed.Key == Item; });
}

void UInventoryScreenWidget::DestroyItem(UInventoryItem* Item)
{
	if (ATypicalShooterPlayerController* Controller = GetShooterController())
	{
		Controller->RequestDestroyItem(Item);
	}
}

#undef LOCTEXT_NAMESPACE
