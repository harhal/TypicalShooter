#include "ItemEditor/SItemPortsPanel.h"

#include "EditorLook/EditorLook.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "GameplayTagsManager.h"
#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemEditor/ItemEditorSettings.h"
#include "ItemEditor/ItemPortLook.h"
#include "ItemEditor/ItemPortsEdit.h"
#include "Items/ItemDefinition.h"
#include "Items/ItemTags.h"
#include "SItemPortsHex.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SItemPortsPanel::Construct(const FArguments& InArgs, UItemDefinition* InItem)
{
	Item = InItem;
	const UItemEditorSettings& Look = UItemEditorSettings::Get();
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(EditorLook::Padding(EEditorSpace::Normal))
		[
			SNew(SComboButton)
			.OnGetMenuContent(this, &SItemPortsPanel::MakeLayoutMenu)
			.ButtonContent()[SNew(STextBlock).Text_Lambda([this] { return GetLayoutName(GetLayout()); })]
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SItemPortsHex)
			.HexSize(Look.HexSize)
			.IconSize(Look.IconSize)
			.LineColor(Look.LineColor)
			.Ports(this, &SItemPortsPanel::GetPorts)
			.Icon(this, &SItemPortsPanel::GetIcon)
			.OnFaceClicked(this, &SItemPortsPanel::OpenPortMenu)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(EditorLook::Padding(EEditorSpace::Normal))
		[
			SNew(STextBlock).Text(this, &SItemPortsPanel::GetHint).AutoWrapText(true)
		]
	];
}

int32 SItemPortsPanel::GetLayout() const
{
	return Item.IsValid() && Layout < ItemPortsEdit::GetLayoutCount(*Item) ? Layout : INDEX_NONE; // the layout may be deleted in the details
}

void SItemPortsPanel::SetLayout(const int32 InLayout)
{
	Layout = InLayout;
}

bool SItemPortsPanel::SetPort(const EHexFace Face, const FGameplayTag& Takes)
{
	return Item.IsValid() && ItemPortsEdit::SetPort(*Item, GetLayout(), Face, Takes);
}

TArray<FItemPort> SItemPortsPanel::GetPorts() const
{
	const TArray<FItemPort>* Ports = Item.IsValid() ? ItemPortsEdit::Find(*Item, GetLayout()) : nullptr;
	return Ports ? *Ports : TArray<FItemPort>();
}

UTexture2D* SItemPortsPanel::GetIcon() const
{
	const FInfo_ItemFragment* Info = Item.IsValid() ? Item->Manifest.GetFragmentOfType<FInfo_ItemFragment>() : nullptr;
	return Info ? Info->Icon.Get() : nullptr;
}

FText SItemPortsPanel::GetHint() const
{
	const bool bHasPorts = Item.IsValid() && ItemPortsEdit::Find(*Item, GetLayout());
	return UItemEditorSettings::GetText(bHasPorts ? EItemEditorText::PortsHint : EItemEditorText::NoBuild);
}

FText SItemPortsPanel::GetLayoutName(const int32 InLayout)
{
	return InLayout == INDEX_NONE ? UItemEditorSettings::GetText(EItemEditorText::OwnPorts)
		: FText::Format(UItemEditorSettings::GetText(EItemEditorText::PortLayout), InLayout + 1);
}

TSharedRef<SWidget> SItemPortsPanel::MakeLayoutMenu()
{
	FMenuBuilder Menu(true, nullptr);
	const int32 Count = Item.IsValid() ? ItemPortsEdit::GetLayoutCount(*Item) : 0;
	for (int32 Index = INDEX_NONE; Index < Count; ++Index)
	{
		Menu.AddMenuEntry(GetLayoutName(Index), FText::GetEmpty(), FSlateIcon(), FUIAction(FExecuteAction::CreateSP(this, &SItemPortsPanel::SetLayout, Index)));
	}
	return Menu.MakeWidget();
}

void SItemPortsPanel::OpenPortMenu(const EHexFace Face)
{
	if (!Item.IsValid() || !ItemPortsEdit::Find(*Item, GetLayout()))
	{
		return;
	}
	FMenuBuilder Menu(true, nullptr);
	AddPortEntry(Menu, Face, FGameplayTag(), UItemEditorSettings::GetText(EItemEditorText::NoPort));
	Menu.BeginSection(NAME_None, UItemEditorSettings::GetText(EItemEditorText::RolesSection));
	for (const FItemRoleInfo& Role : GetDefault<UItemBuildSettings>()->Roles)
	{
		AddPortEntry(Menu, Face, Role.Role, Role.Name);
	}
	Menu.EndSection();
	Menu.BeginSection(NAME_None, UItemEditorSettings::GetText(EItemEditorText::ResourcesSection));
	for (const FGameplayTag& Kind : UGameplayTagsManager::Get().RequestGameplayTagChildren(ItemTags::Item_Kind))
	{
		AddPortEntry(Menu, Face, Kind, ItemPortLook::GetName(Kind));
	}
	Menu.EndSection();
	FSlateApplication::Get().PushMenu(AsShared(), FWidgetPath(), Menu.MakeWidget(), FSlateApplication::Get().GetCursorPos(), FPopupTransitionEffect::ContextMenu);
}

void SItemPortsPanel::AddPortEntry(FMenuBuilder& Menu, const EHexFace Face, const FGameplayTag& Takes, const FText& Name)
{
	Menu.AddMenuEntry(Name, FText::GetEmpty(), FSlateIcon(),
		FUIAction(FExecuteAction::CreateSPLambda(this, [this, Face, Takes] { SetPort(Face, Takes); })));
}
