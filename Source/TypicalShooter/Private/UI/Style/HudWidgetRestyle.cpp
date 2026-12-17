#include "HudWidgetRestyle.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "WidgetBlueprint.h"
#include "HudAssetPackages.h"
#include "Blueprint/WidgetTree.h"
#include "Algo/Find.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "UI/Style/HudStyle.h"
#include "Components/TextBlock.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "UI/Style/HudTextStyle.h"

namespace HudWidgetRestyle
{
	const TCHAR* const Blueprints[] = {
		TEXT("/Game/Inventory/UI/BP_InteractionItem"),
		TEXT("/Game/Inventory/UI/BP_KeyHint"),
		TEXT("/Game/Inventory/UI/BP_InventoryGrid"),
		TEXT("/Game/Inventory/UI/BP_ContainerGrid"),
		TEXT("/Game/Inventory/UI/BP_ItemInfo"),
	};

	struct FTextRule
	{
		const TCHAR* Blueprint; // asset name
		const TCHAR* Widget;
		EHudFont Role;
		EHudColor Color;
	};

	constexpr FTextRule Rules[] = {
		{TEXT("BP_KeyHint"), TEXT("KeyText"), EHudFont::Heading, EHudColor::Interactive},
		{TEXT("BP_InventoryGrid"), TEXT("TextBlock_311"), EHudFont::Heading, EHudColor::Text},
		{TEXT("BP_ContainerGrid"), TEXT("TextBlock_311"), EHudFont::Heading, EHudColor::Text},
		{TEXT("BP_ItemInfo"), TEXT("TextBlock_81"), EHudFont::Heading, EHudColor::Text},
	};

	bool IsInsideButton(const UWidget& Widget)
	{
		for (const UWidget* Parent = Widget.GetParent(); Parent; Parent = Parent->GetParent())
		{
			if (Parent->IsA<UButton>())
			{
				return true;
			}
		}
		return false;
	}

	void StyleText(const FString& BlueprintName, UTextBlock& Text)
	{
		for (const FTextRule& Rule : Rules)
		{
			if (BlueprintName == Rule.Blueprint && Text.GetName() == Rule.Widget)
			{
				HudTextStyle::Apply(Text, Rule.Role, Rule.Color);
				return;
			}
		}
		HudTextStyle::Apply(Text, EHudFont::Body, IsInsideButton(Text) ? EHudColor::Interactive : EHudColor::Text);
	}

	/** Panels whose root gets wrapped in the pixel frame (a UBorder named HudFrame). */
	const TCHAR* const FramedPanels[] = {TEXT("BP_InventoryGrid"), TEXT("BP_ContainerGrid"), TEXT("BP_ItemInfo")};

	const FName FrameName(TEXT("HudFrame"));

	void FrameRoot(UWidgetBlueprint& Blueprint)
	{
		UWidgetTree& Tree = *Blueprint.WidgetTree;
		UBorder* Frame = Cast<UBorder>(Tree.RootWidget);
		if (!Frame || Frame->GetFName() != FrameName)
		{
			UWidget* OldRoot = Tree.RootWidget;
			Frame = Tree.ConstructWidget<UBorder>(UBorder::StaticClass(), FrameName);
			Tree.RootWidget = Frame;
			Frame->SetContent(OldRoot);
			Blueprint.OnVariableAdded(FrameName); // the compiler wants a GUID for every source widget
		}
		Frame->SetBrush(HudStyle::FrameBrush(EHudColor::Frame));
		Frame->SetPadding(HudStyle::FramePadding() * 2.f);
	}

	/** Buttons: framed, gold on hover / press; the key hint's key cap is gold all the time. */
	void StyleButton(const FString& BlueprintName, UButton& Button)
	{
		const bool bKeyCap = BlueprintName == TEXT("BP_KeyHint");
		FButtonStyle Style = Button.GetStyle();
		Style.SetNormal(HudStyle::FrameBrush(bKeyCap ? EHudColor::Interactive : EHudColor::Frame));
		Style.SetHovered(HudStyle::FrameBrush(EHudColor::Interactive));
		Style.SetPressed(HudStyle::FrameBrush(EHudColor::Interactive));
		Style.SetDisabled(HudStyle::FrameBrush(EHudColor::TextDim));
		Style.SetNormalPadding(HudStyle::FramePadding());
		Style.SetPressedPadding(HudStyle::FramePadding());
		Button.SetStyle(Style);
		// A clicked button must not keep the keyboard focus: Slate would spend Tab / arrows / Enter on navigation
		// (InventoryUI R-S10). The setter is protected.
		const FBoolProperty* Focusable = FindFProperty<FBoolProperty>(UButton::StaticClass(), TEXT("IsFocusable"));
		check(Focusable);
		Focusable->SetPropertyValue_InContainer(&Button, false);
	}

	bool Restyle(const TCHAR* PackagePath)
	{
		UWidgetBlueprint* Blueprint = LoadObject<UWidgetBlueprint>(nullptr, *FString::Printf(TEXT("%s.%s"),
			PackagePath, *FPackageName::GetLongPackageAssetName(PackagePath)));
		if (!Blueprint || !Blueprint->WidgetTree)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: cannot load widget blueprint %s"), PackagePath);
			return false;
		}
		const FString Name = Blueprint->GetName();
		if (Algo::Find(FramedPanels, Name))
		{
			FrameRoot(*Blueprint);
		}
		Blueprint->WidgetTree->ForEachWidget([&Name](UWidget* Widget)
		{
			if (UTextBlock* Text = Cast<UTextBlock>(Widget))
			{
				StyleText(Name, *Text);
			}
			else if (UButton* Button = Cast<UButton>(Widget))
			{
				StyleButton(Name, *Button);
			}
		});
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		return HudAssetPackages::Save(*Blueprint);
	}
}

bool HudWidgetRestyle::RestyleAll()
{
	bool bOk = true;
	for (const TCHAR* PackagePath : Blueprints)
	{
		bOk &= Restyle(PackagePath);
	}
	return bOk;
}

#endif
