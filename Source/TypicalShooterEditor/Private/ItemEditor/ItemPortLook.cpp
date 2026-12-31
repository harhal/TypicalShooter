#include "ItemEditor/ItemPortLook.h"

#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemEditor/ItemEditorSettings.h"

FLinearColor ItemPortLook::GetColor(const FItemPort* Port)
{
	const FItemTagLook* Look = Port ? GetDefault<UItemBuildSettings>()->FindLook(Port->Resource.IsValid() ? Port->Resource : Port->Role) : nullptr;
	return Look ? Look->Color : UItemEditorSettings::Get().NoPortColor;
}

FText ItemPortLook::GetName(const FItemPort* Port)
{
	return Port ? GetName(Port->Resource.IsValid() ? Port->Resource : Port->Role) : FText::GetEmpty();
}

FText ItemPortLook::GetName(const FGameplayTag& Takes)
{
	const FItemTagLook* Look = GetDefault<UItemBuildSettings>()->FindLook(Takes);
	return Look ? Look->Name : FText::FromName(Takes.GetTagLeafName());
}
