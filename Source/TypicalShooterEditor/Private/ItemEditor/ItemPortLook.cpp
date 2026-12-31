#include "ItemEditor/ItemPortLook.h"

#include "ItemBuild/ItemBuildFragment.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "ItemEditor/ItemEditorSettings.h"

FLinearColor ItemPortLook::GetColor(const FItemPort* Port)
{
	const UItemEditorSettings& Look = UItemEditorSettings::Get();
	if (Port && Port->Resource.IsValid())
	{
		return Look.ResourceColor;
	}
	const FItemRoleInfo* Role = Port ? GetDefault<UItemBuildSettings>()->FindRole(Port->Role) : nullptr;
	return Role ? Role->Color : Look.NoPortColor;
}

FText ItemPortLook::GetName(const FItemPort* Port)
{
	return Port ? GetName(Port->Resource.IsValid() ? Port->Resource : Port->Role) : FText::GetEmpty();
}

FText ItemPortLook::GetName(const FGameplayTag& Takes)
{
	const FItemRoleInfo* Role = GetDefault<UItemBuildSettings>()->FindRole(Takes);
	return Role ? Role->Name : FText::FromName(Takes.GetTagLeafName());
}
