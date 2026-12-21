#include "Input/GameInputDefinitions.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "PlayerMappableKeySettings.h"
#include "TypicalShooter.h"

namespace GameInputPrivate
{
	const EGameInputContext Contexts[] = {EGameInputContext::Gameplay, EGameInputContext::Attack, EGameInputContext::Inventory,
		EGameInputContext::Dialog};

	FString MakeObjectPath(const FString& Folder, const FName Name)
	{
		return FString::Printf(TEXT("%s/%s.%s"), *Folder, *Name.ToString(), *Name.ToString());
	}

	/** The context's mappings (none if the asset is missing); a reference into the asset, never a copy. */
	const TArray<FEnhancedActionKeyMapping>& GetMappings(const EGameInputContext Context)
	{
		static const TArray<FEnhancedActionKeyMapping> None;
		const UInputMappingContext* Asset = GameInput::LoadContext(Context);
		return Asset ? Asset->GetMappings() : None;
	}

	bool IsAction(const FEnhancedActionKeyMapping& Mapping, const FName Action)
	{
		return Mapping.Action && Mapping.Action->GetFName() == Action;
	}

	/** The action's first keyboard / mouse mapping and its slot (index among the action's mappings in that context). */
	const FEnhancedActionKeyMapping* FindKeyboardMapping(const FName Action, int32& OutSlot)
	{
		for (const EGameInputContext Context : Contexts)
		{
			int32 Slot = 0;
			for (const FEnhancedActionKeyMapping& Mapping : GetMappings(Context))
			{
				if (!IsAction(Mapping, Action))
				{
					continue;
				}
				if (!Mapping.Key.IsGamepadKey())
				{
					OutSlot = Slot;
					return &Mapping;
				}
				++Slot;
			}
		}
		return nullptr;
	}
}

FString GameInput::GetActionsFolder()
{
	return TEXT("/Game/Input/Actions/Common/Common/Common");
}

FString GameInput::GetContextsFolder()
{
	return TEXT("/Game/Input/Contexts/Common/Common/Common");
}

FName GameInput::GetContextName(const EGameInputContext Context)
{
	switch (Context)
	{
	case EGameInputContext::Gameplay: return TEXT("IMC_Gamepad");
	case EGameInputContext::Inventory: return TEXT("IMC_Inventory");
	case EGameInputContext::Attack: return TEXT("IMC_Attack");
	case EGameInputContext::Dialog: return TEXT("IMC_Dialog");
	}
	return NAME_None;
}

TConstArrayView<EGameInputContext> GameInput::GetContexts()
{
	return GameInputPrivate::Contexts;
}

UInputAction* GameInput::LoadAction(const FName Name)
{
	UInputAction* Action = LoadObject<UInputAction>(nullptr, *GameInputPrivate::MakeObjectPath(GetActionsFolder(), Name));
	UE_CLOG(!Action, LogTypicalShooter, Error, TEXT("GameInput: no input action %s in %s"), *Name.ToString(), *GetActionsFolder());
	return Action;
}

UInputMappingContext* GameInput::LoadContext(const EGameInputContext Context)
{
	const FName Name = GetContextName(Context);
	UInputMappingContext* Asset = LoadObject<UInputMappingContext>(nullptr, *GameInputPrivate::MakeObjectPath(GetContextsFolder(), Name));
	UE_CLOG(!Asset, LogTypicalShooter, Error, TEXT("GameInput: no mapping context %s in %s"), *Name.ToString(), *GetContextsFolder());
	return Asset;
}

TArray<const UInputAction*> GameInput::GetMappableActions()
{
	TArray<const UInputAction*> Actions;
	for (const EGameInputContext Context : GetContexts())
	{
		for (const FEnhancedActionKeyMapping& Mapping : GameInputPrivate::GetMappings(Context))
		{
			if (Mapping.Action && Mapping.Action->GetPlayerMappableKeySettings())
			{
				Actions.AddUnique(Mapping.Action);
			}
		}
	}
	return Actions;
}

FName GameInput::GetMappingName(const UInputAction& Action)
{
	const UPlayerMappableKeySettings* Settings = Action.GetPlayerMappableKeySettings();
	return Settings ? Settings->Name : NAME_None;
}

EPlayerMappableKeySlot GameInput::GetKeyboardSlot(const FName Action)
{
	int32 Slot = 0;
	return GameInputPrivate::FindKeyboardMapping(Action, Slot) ? static_cast<EPlayerMappableKeySlot>(Slot) : EPlayerMappableKeySlot::Unspecified;
}

FKey GameInput::GetDefaultKeyboardKey(const FName Action)
{
	int32 Slot = 0;
	const FEnhancedActionKeyMapping* Mapping = GameInputPrivate::FindKeyboardMapping(Action, Slot);
	return Mapping ? Mapping->Key : EKeys::Invalid;
}

FKey GameInput::FindGamepadKey(const EGameInputContext Context, const FName Action)
{
	const FEnhancedActionKeyMapping* Mapping = GameInputPrivate::GetMappings(Context).FindByPredicate(
		[Action](const FEnhancedActionKeyMapping& Each) { return GameInputPrivate::IsAction(Each, Action) && Each.Key.IsGamepadKey(); });
	return Mapping ? Mapping->Key : EKeys::Invalid;
}

FKey GameInput::FindKeyInAnyContext(const FName Action, const bool bGamepad)
{
	TArray<FAssetData> Contexts;
	FAssetRegistryModule::GetRegistry().GetAssetsByPath(FName(GetContextsFolder()), Contexts);
	Contexts.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
	for (const FAssetData& Asset : Contexts)
	{
		const UInputMappingContext* Context = Cast<UInputMappingContext>(Asset.GetAsset());
		const FEnhancedActionKeyMapping* Mapping = Context ? Context->GetMappings().FindByPredicate([Action, bGamepad](const FEnhancedActionKeyMapping& Each)
			{ return GameInputPrivate::IsAction(Each, Action) && Each.Key.IsGamepadKey() == bGamepad; }) : nullptr;
		if (Mapping)
		{
			return Mapping->Key;
		}
	}
	return EKeys::Invalid;
}
