#include "ItemEditor/SItemBenchPanel.h"

#include "AssetRegistry/IAssetRegistry.h"
#include "EditorLook/EditorLook.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "HhGridFunctions.h"
#include "HhGridPanel.h"
#include "IDetailsView.h"
#include "ItemEditor/ItemBench.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "Items/ItemDefinition.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "SItemBenchCount.h"
#include "SItemPortsHex.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace SItemBenchPanelPrivate
{
	FText GetName(const UItemDefinition& Item)
	{
		const FInfo_ItemFragment* Info = Item.Manifest.GetFragmentOfType<FInfo_ItemFragment>();
		return Info && !Info->DisplayName.IsEmpty() ? Info->DisplayName : FText::FromString(Item.GetName());
	}

	/** Every item of the game with a place in a build, by name. */
	TArray<const UItemDefinition*> LoadItems()
	{
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssetsByClass(UItemDefinition::StaticClass()->GetClassPathName(), Assets);
		TArray<const UItemDefinition*> Items;
		for (const FAssetData& Asset : Assets)
		{
			const UItemDefinition* Item = Cast<UItemDefinition>(Asset.GetAsset());
			if (Item && Item->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>())
			{
				Items.Add(Item);
			}
		}
		Items.Sort([](const UItemDefinition& A, const UItemDefinition& B) { return GetName(A).CompareTo(GetName(B)) < 0; });
		return Items;
	}
}

void SItemBenchPanel::Construct(const FArguments& InArgs, UItemDefinition* InItem)
{
	Item = InItem;
	Bench.Reset(NewObject<UItemBench>());
	if (InItem)
	{
		Bench->Start(*InItem);
	}
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeSettings()
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Normal))
		[
			SNew(STextBlock).Text(UItemEditorSettings::GetText(EItemEditorText::BenchHint)).AutoWrapText(true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(EditorLook::Padding(EEditorSpace::Normal))
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)[MakeGrid()]
		]
		+ SVerticalBox::Slot().FillHeight(1.f)
		[
			SNew(SItemBenchCount, *Bench)
		]
	];
}

TSharedRef<SWidget> SItemBenchPanel::MakeSettings() const
{
	FDetailsViewArgs Args;
	Args.bAllowSearch = false;
	Args.bShowOptions = false;
	Args.bShowScrollBar = false;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	const TSharedRef<IDetailsView> Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
	Details->SetObject(Bench.Get());
	return Details;
}

TSharedRef<SWidget> SItemBenchPanel::MakeGrid()
{
	const int32 Rings = UItemEditorSettings::Get().BenchRings;
	const int32 Across = 2 * Rings + 1;
	const TSharedRef<SHhGridPanel> Grid = SNew(SHhGridPanel).HexSize(UItemEditorSettings::Get().BenchHexSize).HorizontalSize(Across).VerticalSize(Across);
	for (int32 Q = -Rings; Q <= Rings; ++Q)
	{
		for (int32 R = -Rings; R <= Rings; ++R)
		{
			const FHhAxialCoord Location(Q, R);
			if (UHhGridFunctions::GetHexDistance(Location, UItemBench::GetSlot()) <= Rings)
			{
				Grid->AddSlot(Location)[MakeCell(Location)];
			}
		}
	}
	return Grid;
}

TSharedRef<SWidget> SItemBenchPanel::MakeCell(const FHhAxialCoord& Location)
{
	const UItemEditorSettings& Look = UItemEditorSettings::Get();
	return SNew(SItemPortsHex)
		.HexSize(Look.BenchHexSize)
		.IconSize(Look.BenchIconSize)
		.LineColor(Location == UItemBench::GetSlot() ? Look.SlotLineColor : Look.LineColor)
		.Ports(this, &SItemBenchPanel::GetPorts, Location)
		.Icon(this, &SItemBenchPanel::GetIcon, Location)
		.Strength(this, &SItemBenchPanel::GetStrength, Location)
		.OnClicked(this, &SItemBenchPanel::HandleCellClicked, Location);
}

TArray<FItemPort> SItemBenchPanel::GetPorts(const FHhAxialCoord Location) const
{
	const FItemBenchItem* Placed = Bench->Find(Location);
	const FItemBuild_ItemFragment* Build = Placed ? Placed->Manifest.GetFragmentOfType<FItemBuild_ItemFragment>() : nullptr;
	TArray<FItemPort> Ports = Build ? Build->Ports : TArray<FItemPort>();
	for (FItemPort& Port : Ports)
	{
		Port.Face = Port.GetFace(Placed->Rotation);
	}
	return Ports;
}

UTexture2D* SItemBenchPanel::GetIcon(const FHhAxialCoord Location) const
{
	const FItemBenchItem* Placed = Bench->Find(Location);
	const FInfo_ItemFragment* Info = Placed ? Placed->Manifest.GetFragmentOfType<FInfo_ItemFragment>() : nullptr;
	return Info ? Info->Icon.Get() : nullptr;
}

float SItemBenchPanel::GetStrength(const FHhAxialCoord Location) const
{
	return Bench->IsWorking(Location) ? 1.f : UItemEditorSettings::Get().IdleStrength;
}

void SItemBenchPanel::HandleCellClicked(const FKey Button, const FHhAxialCoord Location)
{
	if (Button == EKeys::RightMouseButton)
	{
		Bench->Rotate(Location);
	}
	else if (Button == EKeys::LeftMouseButton)
	{
		OpenMenu(Location);
	}
}

void SItemBenchPanel::OpenMenu(const FHhAxialCoord& Location)
{
	FMenuBuilder Menu(true, nullptr);
	if (Bench->Find(Location))
	{
		Menu.AddMenuEntry(UItemEditorSettings::GetText(EItemEditorText::BenchRotate), FText::GetEmpty(), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSPLambda(this, [this, Location] { Bench->Rotate(Location); })));
		Menu.AddMenuEntry(UItemEditorSettings::GetText(EItemEditorText::BenchRemove), FText::GetEmpty(), FSlateIcon(),
			FUIAction(FExecuteAction::CreateSPLambda(this, [this, Location] { Bench->Remove(Location); })));
	}
	Menu.BeginSection(NAME_None, UItemEditorSettings::GetText(EItemEditorText::BenchPutSection));
	if (Item.IsValid())
	{
		AddPutEntry(Menu, Location, *Item, FText::Format(UItemEditorSettings::GetText(EItemEditorText::BenchEdited), SItemBenchPanelPrivate::GetName(*Item)));
	}
	for (const UItemDefinition* Each : SItemBenchPanelPrivate::LoadItems())
	{
		if (Each != Item)
		{
			AddPutEntry(Menu, Location, *Each, SItemBenchPanelPrivate::GetName(*Each));
		}
	}
	Menu.EndSection();
	FSlateApplication::Get().PushMenu(AsShared(), FWidgetPath(), Menu.MakeWidget(), FSlateApplication::Get().GetCursorPos(), FPopupTransitionEffect::ContextMenu);
}

void SItemBenchPanel::AddPutEntry(FMenuBuilder& Menu, const FHhAxialCoord& Location, const UItemDefinition& Definition, const FText& Name)
{
	Menu.AddMenuEntry(Name, FText::GetEmpty(), FSlateIcon(),
		FUIAction(FExecuteAction::CreateSPLambda(this, [this, Location, Put = TWeakObjectPtr<const UItemDefinition>(&Definition)]
		{
			if (Put.IsValid())
			{
				Bench->Put(Location, *Put);
			}
		})));
}
