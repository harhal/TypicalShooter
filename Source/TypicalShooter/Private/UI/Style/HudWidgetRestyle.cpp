#include "HudWidgetRestyle.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "BaseWidgetBlueprint.h"
#include "HudAssetPackages.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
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

	bool Restyle(const TCHAR* PackagePath)
	{
		UBaseWidgetBlueprint* Blueprint = LoadObject<UBaseWidgetBlueprint>(nullptr, *FString::Printf(TEXT("%s.%s"),
			PackagePath, *FPackageName::GetLongPackageAssetName(PackagePath)));
		if (!Blueprint || !Blueprint->WidgetTree)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ImportHudAssets: cannot load widget blueprint %s"), PackagePath);
			return false;
		}
		const FString Name = Blueprint->GetName();
		Blueprint->WidgetTree->ForEachWidget([&Name](UWidget* Widget)
		{
			if (UTextBlock* Text = Cast<UTextBlock>(Widget))
			{
				StyleText(Name, *Text);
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
