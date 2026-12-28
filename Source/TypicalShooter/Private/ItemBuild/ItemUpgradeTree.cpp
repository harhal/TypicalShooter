#include "ItemBuild/ItemUpgradeTree.h"

#include "ItemBuild/ItemBuildFragment.h"

namespace ItemUpgradeTree
{
	namespace Private
	{
		/** Item is already on the way from the root to Node. */
		bool IsInChain(const TArray<FItemUpgradeNode>& Nodes, int32 Node, const int32 Item)
		{
			for (; Node != INDEX_NONE; Node = Nodes[Node].Parent)
			{
				if (Nodes[Node].Item == Item)
				{
					return true;
				}
			}
			return false;
		}

		int32 GetDepth(const TArray<FItemUpgradeNode>& Nodes, int32 Node)
		{
			int32 Depth = 0;
			for (; Nodes[Node].Parent != INDEX_NONE; Node = Nodes[Node].Parent)
			{
				++Depth;
			}
			return Depth;
		}
	}

	TArray<FItemUpgradeNode> Build(TConstArrayView<FItemBuildPlacement> Items, const int32 Root, const int32 MaxDepth)
	{
		if (!Items.IsValidIndex(Root) || !Items[Root].Build)
		{
			return {};
		}
		TMap<FHhAxialCoord, int32> Cells;
		for (int32 Index = 0; Index < Items.Num(); ++Index)
		{
			Cells.FindOrAdd(Items[Index].Location, Index);
		}

		TArray<FItemUpgradeNode> Nodes;
		Nodes.Add({ Root });
		// Nodes added on the way are visited too: breadth first.
		for (int32 Node = 0; Node < Nodes.Num(); ++Node)
		{
			const FItemBuildPlacement& Base = Items[Nodes[Node].Item];
			if (Base.Build->Ports.IsEmpty() || Private::GetDepth(Nodes, Node) >= MaxDepth)
			{
				continue;
			}
			for (int32 FaceIndex = 0; FaceIndex < HexFaces::Num; ++FaceIndex)
			{
				const EHexFace Face = HexFaces::FromIndex(FaceIndex);
				const FItemPort* Port = Base.Build->FindPort(Face, Base.Rotation);
				const int32* Item = Port ? Cells.Find(HexFaces::GetNeighbor(Base.Location, Face)) : nullptr;
				const FItemBuild_ItemFragment* Upgrade = Item ? Items[*Item].Build : nullptr;
				if (Upgrade && Upgrade->HasRole(Port->Role) && !Private::IsInChain(Nodes, Node, *Item))
				{
					Nodes.Add({ *Item, Node, Port });
				}
			}
		}
		return Nodes;
	}
}
