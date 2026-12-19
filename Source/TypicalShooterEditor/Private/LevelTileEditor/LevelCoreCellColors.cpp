#include "LevelTileEditor/LevelCoreCellColors.h"

FLinearColor LevelCoreCellColors::Get(const ELevelTileCellRole Role)
{
	return LevelTileCells::GetColor(Role);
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
