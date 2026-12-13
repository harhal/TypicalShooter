// Checks of tile sets and styles, data validation reports (LevelTiles R6).

#include "LevelGen/Tiles/LevelTileValidation.h"

#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"
#include "LevelGen/Tiles/LevelTileStyle.h"
#include "Misc/DataValidation.h"

namespace LevelTileSetValidationPrivate
{
	/** Every piece of the builder has one of these; railings, grates and niches have grey defaults or are optional. */
	const ELevelTileRole RequiredRoles[] = {ELevelTileRole::Floor, ELevelTileRole::Ramp, ELevelTileRole::Wall, ELevelTileRole::Doorway,
		ELevelTileRole::Stripe, ELevelTileRole::DoorStripe, ELevelTileRole::Chamfer};

	const ELevelTileRole AllRoles[] = {ELevelTileRole::Floor, ELevelTileRole::Ramp, ELevelTileRole::Wall, ELevelTileRole::Doorway,
		ELevelTileRole::Stripe, ELevelTileRole::DoorStripe, ELevelTileRole::Chamfer, ELevelTileRole::Railing, ELevelTileRole::Grate,
		ELevelTileRole::Niche, ELevelTileRole::Decor, ELevelTileRole::Pillar, ELevelTileRole::WallNiche, ELevelTileRole::Core,
		ELevelTileRole::SpawnPoint, ELevelTileRole::RewardPoint, ELevelTileRole::CornerDecor};

	FString GetRoleName(const ELevelTileRole Role)
	{
		return StaticEnum<ELevelTileRole>()->GetNameStringByValue(static_cast<int64>(Role));
	}

	bool HasGeneralTile(const ULevelTileSet& Set, const ELevelTileRole Role)
	{
		return Set.Tiles.ContainsByPredicate([Role](const ULevelTile* Tile)
		{
			return Tile && Tile->Role == Role && Tile->Weight > 0.f && Tile->RoomKinds.IsEmpty() && Tile->Layers == 0;
		});
	}

	/** Colour parameters the theme sets. */
	TArray<FName> GetSetColors(const FLevelVisualTheme& Theme)
	{
		TArray<FName> Names;
		if (Theme.bBaseColor) { Names.Add(FLevelVisualTheme::BaseParameter); }
		if (Theme.bAccentColor) { Names.Add(FLevelVisualTheme::AccentParameter); }
		if (Theme.bEmissiveColor) { Names.Add(FLevelVisualTheme::EmissiveParameter); }
		return Names;
	}
}

TArray<FLevelTileIssue> LevelTileValidation::CheckSet(const ULevelTileSet& Set)
{
	using namespace LevelTileSetValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	const int32 Empty = Set.Tiles.FilterByPredicate([](const ULevelTile* Tile) { return Tile == nullptr; }).Num();
	if (Empty > 0)
	{
		Issues.Add({ELevelTileIssueSeverity::Warning, FString::Printf(TEXT("%d empty entries in Tiles."), Empty)});
	}
	TArray<FString> Missing;
	for (const ELevelTileRole Role : RequiredRoles)
	{
		if (!HasGeneralTile(Set, Role))
		{
			Missing.Add(GetRoleName(Role));
		}
	}
	// Enemies appear only at spawn points (LevelGenerationRules B6), of the spawn tiles: without one the grey hatch stands in.
	if (!Set.Tiles.ContainsByPredicate([](const ULevelTile* Tile) { return Tile && Tile->Role == ELevelTileRole::SpawnPoint && Tile->Weight > 0.f; }))
	{
		Issues.Add({ELevelTileIssueSeverity::Warning, TEXT("No Spawn Point tile: enemies appear from the grey spawn hatch on arenas (LevelGenerationRules B4a).")});
	}
	if (!Missing.IsEmpty())
	{
		Issues.Add({ELevelTileIssueSeverity::Warning, FString::Printf(
			TEXT("No general tile (without filters) for %s: such pieces come from the biome's fields."), *FString::Join(Missing, TEXT(", ")))});
	}
	return Issues;
}

TArray<FLevelTileIssue> LevelTileValidation::CheckStyle(const ULevelTileStyle& Style)
{
	using namespace LevelTileSetValidationPrivate;
	TArray<FLevelTileIssue> Issues;
	const TArray<FName> Colors = GetSetColors(Style.Theme);
	TSet<const UMaterialInterface*> Checked;
	for (const ELevelTileRole Role : AllRoles)
	{
		const UMaterialInterface* Material = Style.Theme.GetMaterial(Role).LoadSynchronous();
		if (!Material || Checked.Contains(Material))
		{
			continue;
		}
		Checked.Add(Material);
		for (const FName Color : Colors)
		{
			FLinearColor Value;
			if (!Material->GetVectorParameterValue(FHashedMaterialParameterInfo(Color), Value))
			{
				Issues.Add({ELevelTileIssueSeverity::Warning, FString::Printf(TEXT("Material %s (%s) has no vector parameter %s: the style's colour does not reach it."),
					*Material->GetName(), *GetRoleName(Role), *Color.ToString())});
			}
		}
	}
	return Issues;
}

#if WITH_EDITOR
EDataValidationResult LevelTileValidation::Report(const TArray<FLevelTileIssue>& Issues, FDataValidationContext& Context)
{
	EDataValidationResult Result = EDataValidationResult::Valid;
	for (const FLevelTileIssue& Issue : Issues)
	{
		if (Issue.Severity == ELevelTileIssueSeverity::Error)
		{
			Context.AddError(FText::FromString(Issue.Message));
			Result = EDataValidationResult::Invalid;
		}
		else
		{
			Context.AddWarning(FText::FromString(Issue.Message));
		}
	}
	return Result;
}
#endif

#if WITH_EDITOR
EDataValidationResult ULevelTileSet::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(LevelTileValidation::CheckSet(*this), Context));
}

EDataValidationResult ULevelTileStyle::IsDataValid(FDataValidationContext& Context) const
{
	return CombineDataValidationResults(Super::IsDataValid(Context), LevelTileValidation::Report(LevelTileValidation::CheckStyle(*this), Context));
}
#endif
