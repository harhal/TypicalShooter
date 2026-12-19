#include "LevelTileEditor/LevelCoreCellColors.h"

FLinearColor LevelCoreCellColors::Get(const ELevelTileCellRole Role)
{
	switch (Role)
	{
	case ELevelTileCellRole::Solid: return FLinearColor(0.35f, 0.35f, 0.38f);
	case ELevelTileCellRole::Cover: return FLinearColor(0.15f, 0.45f, 0.95f);
	case ELevelTileCellRole::Walkable: return FLinearColor(0.25f, 0.75f, 0.35f);
	case ELevelTileCellRole::Free: return FLinearColor(0.85f, 0.85f, 0.85f);
	case ELevelTileCellRole::SpawnPoint: return FLinearColor(0.95f, 0.2f, 0.2f);
	case ELevelTileCellRole::RewardPoint: return FLinearColor(1.f, 0.75f, 0.1f);
	}
	return FLinearColor::White;
}

TArray<ELevelTileCellRole> LevelCoreCellColors::GetRoles()
{
	TArray<ELevelTileCellRole> Roles;
	for (int64 Value = 0; Value < StaticEnum<ELevelTileCellRole>()->GetMaxEnumValue(); ++Value)
	{
		Roles.Add(static_cast<ELevelTileCellRole>(Value));
	}
	return Roles;
}

FText LevelCoreCellColors::GetName(const ELevelTileCellRole Role)
{
	return StaticEnum<ELevelTileCellRole>()->GetDisplayNameTextByValue(static_cast<int64>(Role));
}
