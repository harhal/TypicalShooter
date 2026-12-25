#include "LevelTileEditor/LevelCoreCellsEdit.h"

#include "LevelGen/Tiles/LevelCoreFootprint.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Engine/Blueprint.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "ScopedTransaction.h"

namespace LevelCoreCellsEditPrivate
{
	const FHhAxialCoord Anchor(0, 0);

	FProperty* GetCellsProperty()
	{
		return FindFProperty<FProperty>(ALevelCellsTileActor::StaticClass(), GET_MEMBER_NAME_CHECKED(ALevelCellsTileActor, Cells));
	}

	/**
	 * An edit of the cells of Core and, when it is a class's default object, of the loaded children and instances that have
	 * its cells as their own (what the details panel does); recorded for undo.
	 */
	class FEdit
	{
	public:
		explicit FEdit(ALevelCellsTileActor& InCore)
			: Core(InCore)
		{
			TArray<UObject*> Children;
			Core.GetArchetypeInstances(Children);
			for (UObject* Child : Children)
			{
				if (GetCellsProperty()->Identical_InContainer(Child, &Core))
				{
					Followers.Add(CastChecked<ALevelCellsTileActor>(Child));
				}
			}
			Core.Modify();
			Core.PreEditChange(GetCellsProperty());
			if (Core.Cells.IsEmpty())
			{
				Core.Cells.Add({Anchor, ELevelTileCellRole::Solid});
			}
		}

		~FEdit()
		{
			for (ALevelCellsTileActor* Follower : Followers)
			{
				Follower->Modify(false);
				Follower->Cells = Core.Cells;
			}
			FPropertyChangedEvent Event(GetCellsProperty(), EPropertyChangeType::ValueSet);
			Core.PostEditChangeProperty(Event);
			UBlueprint* Blueprint = Cast<UBlueprint>(Core.GetClass()->ClassGeneratedBy);
			if (Blueprint && Core.HasAnyFlags(RF_ClassDefaultObject))
			{
				FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
			}
		}

	private:
		ALevelCellsTileActor& Core;
		TArray<ALevelCellsTileActor*> Followers;
	};

	FLevelTileCell* Find(ALevelCellsTileActor& Core, const FHhAxialCoord& Offset)
	{
		return Core.Cells.FindByPredicate([&Offset](const FLevelTileCell& Cell) { return Cell.Offset == Offset; });
	}

	bool TakesPoint(const TOptional<ELevelTileCellRole> Role)
	{
		return !Role.IsSet() || *Role == ELevelTileCellRole::Free || *Role == ELevelTileCellRole::Walkable;
	}
}

TOptional<ELevelTileCellRole> LevelCoreCellsEdit::GetRole(const ALevelCellsTileActor& Core, const FHhAxialCoord& Offset)
{
	if (Core.Cells.IsEmpty())
	{
		return Offset == LevelCoreCellsEditPrivate::Anchor ? TOptional<ELevelTileCellRole>(ELevelTileCellRole::Solid) : TOptional<ELevelTileCellRole>();
	}
	const FLevelTileCell* Cell = Core.Cells.FindByPredicate([&Offset](const FLevelTileCell& Each) { return Each.Offset == Offset; });
	return Cell ? TOptional<ELevelTileCellRole>(Cell->Role) : TOptional<ELevelTileCellRole>();
}

bool LevelCoreCellsEdit::Paint(ALevelCellsTileActor& Core, const FHhAxialCoord& Offset, const ELevelTileCellRole Role)
{
	using namespace LevelCoreCellsEditPrivate;
	if (GetRole(Core, Offset) == Role)
	{
		return false;
	}
	const FScopedTransaction Transaction(LevelTileEditorText::Get(ELevelTileEditorText::PaintCellUndo));
	const FEdit Edit(Core);
	if (FLevelTileCell* Cell = Find(Core, Offset))
	{
		Cell->Role = Role;
	}
	else
	{
		Core.Cells.Add({Offset, Role});
	}
	return true;
}

bool LevelCoreCellsEdit::Erase(ALevelCellsTileActor& Core, const FHhAxialCoord& Offset)
{
	using namespace LevelCoreCellsEditPrivate;
	if (Offset == Anchor || !GetRole(Core, Offset).IsSet())
	{
		return false;
	}
	const FScopedTransaction Transaction(LevelTileEditorText::Get(ELevelTileEditorText::EraseCellUndo));
	const FEdit Edit(Core);
	Core.Cells.RemoveAll([&Offset](const FLevelTileCell& Cell) { return Cell.Offset == Offset; });
	return true;
}

int32 LevelCoreCellsEdit::FillFromPrefab(ALevelCellsTileActor& Core, const FLevelRoomGeometry& Geometry)
{
	using namespace LevelCoreCellsEditPrivate;
	const FLevelTilePoints Points = LevelTilePoints::Collect(Core.GetClass());
	TMap<FHhAxialCoord, ELevelTileCellRole> Wanted;
	auto Want = [&](const TArray<FTransform>& List, const ELevelTileCellRole Role)
	{
		for (const FTransform& Point : List)
		{
			const FHhAxialCoord Offset = LevelCoreFootprint::FindOffset(Point.GetLocation(), Geometry);
			if (TakesPoint(GetRole(Core, Offset)) && GetRole(Core, Offset) != Role)
			{
				Wanted.FindOrAdd(Offset, Role);
			}
		}
	};
	Want(Points.Rewards, ELevelTileCellRole::RewardPoint);
	Want(Points.Spawns, ELevelTileCellRole::SpawnPoint);
	if (Wanted.IsEmpty())
	{
		return 0;
	}
	const FScopedTransaction Transaction(LevelTileEditorText::Get(ELevelTileEditorText::FromPrefabUndo));
	const FEdit Edit(Core);
	for (const TPair<FHhAxialCoord, ELevelTileCellRole>& Pair : Wanted)
	{
		if (FLevelTileCell* Cell = Find(Core, Pair.Key))
		{
			Cell->Role = Pair.Value;
		}
		else
		{
			Core.Cells.Add({Pair.Key, Pair.Value});
		}
	}
	return Wanted.Num();
}
