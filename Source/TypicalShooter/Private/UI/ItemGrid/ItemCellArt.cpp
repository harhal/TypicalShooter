#include "UI/ItemGrid/ItemCellArt.h"

#include "Engine/Texture2D.h"
#include "ItemBuild/ItemBuildSettings.h"
#include "UI/ItemGrid/ItemCellSettings.h"

TSharedRef<const FItemCellArt> FItemCellArt::Get()
{
	static TWeakPtr<const FItemCellArt> Shared;
	TSharedPtr<const FItemCellArt> Art = Shared.Pin();
	if (!Art)
	{
		Art = MakeShared<FItemCellArt>();
		Shared = Art;
	}
	return Art.ToSharedRef();
}

FItemCellArt::FItemCellArt()
{
	const UItemCellSettings& Look = UItemCellSettings::Get();
	Frame = Load(Look.Frame);
	Plate = Load(Look.Plate);
	Arrow = Load(Look.Arrow);
	const UItemBuildSettings& Described = *GetDefault<UItemBuildSettings>();
	for (const FItemRoleInfo& Role : Described.Roles)
	{
		Tags.Add(Role.Role, { Load(Role.Icon), Role.Color });
	}
	for (const FItemKindInfo& Kind : Described.Kinds)
	{
		Tags.Add(Kind.Kind, { Load(Kind.Icon), Kind.Color });
	}
}

FSlateBrush FItemCellArt::Load(const TSoftObjectPtr<UTexture2D>& Texture)
{
	FSlateBrush Brush;
	Brush.DrawAs = ESlateBrushDrawType::NoDrawType;
	if (UTexture2D* Loaded = Texture.LoadSynchronous())
	{
		Textures.Emplace(Loaded);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.SetResourceObject(Loaded);
	}
	return Brush;
}
