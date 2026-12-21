#include "HudWidgetRestyle.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "WidgetBlueprint.h"
#include "HudAssetPackages.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "UI/Style/HudStyle.h"
#include "Components/TextBlock.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "UI/Style/HudTextStyle.h"

namespace HudWidgetRestyle
{
	const TCHAR* const Blueprints[] = {
		TEXT("/Game/UI/Widgets/Common/Common/Common/BP_InteractionItem"),
		TEXT("/Game/UI/Widgets/Common/Common/Common/BP_KeyHint"),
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

	/** Buttons: framed, gold on hover / press; the key hint's key cap is gold all the time. */
	void StyleButton(const FString& BlueprintName, UButton& Button)
	{
		const bool bKeyCap = BlueprintName == TEXT("BP_KeyHint");
		Button.SetStyle(HudStyle::ButtonStyle(bKeyCap ? EHudColor::Interactive : EHudColor::Frame));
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
