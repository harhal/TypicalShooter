#include "LevelTileEditor/SLevelCoreCellsPanel.h"

#include "HhGridFunctions.h"
#include "HhGridPanel.h"
#include "LevelGen/Rooms/LevelCoreSlots.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelStructureTile.h"
#include "LevelGen/Tiles/LevelCellsTile.h"
#include "LevelTileEditor/LevelCoreCellColors.h"
#include "LevelTileEditor/LevelCoreCellsEdit.h"
#include "SLevelCoreCell.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "LevelCoreCellsPanel"

void SLevelCoreCellsPanel::Construct(const FArguments& InArgs)
{
	Core = InArgs._Core;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(4.f)
		[
			MakePalette()
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(4.f, 0.f)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("Hint", "Left click: paint the role. Right click: erase. Black dot: the anchor (prefab origin). Gold marks: the prefab's puzzle slots. Cyan arrows: a structure's parts, pointing where they face. +X right, +Y down."))
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(4.f)
		[
			// The whole grid always fits the tab.
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
			[
				MakeGrid()
			]
		]
	];
}

TSharedRef<SWidget> SLevelCoreCellsPanel::MakePalette()
{
	TSharedRef<SWrapBox> Palette = SNew(SWrapBox).UseAllottedSize(true);
	for (const ELevelTileCellRole Role : LevelCoreCellColors::GetRoles())
	{
		Palette->AddSlot().Padding(2.f)
		[
			SNew(SCheckBox)
			.Style(FAppStyle::Get(), "ToggleButtonCheckbox")
			.IsChecked_Lambda([this, Role] { return Brush == Role ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this, Role](ECheckBoxState) { Brush = Role; })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 2.f)
				[
					SNew(SBox).WidthOverride(12.f).HeightOverride(12.f)
					[
						SNew(SBorder).BorderImage(FAppStyle::GetBrush("WhiteBrush")).BorderBackgroundColor(LevelCoreCellColors::Get(Role))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(2.f, 2.f, 6.f, 2.f)
				[
					SNew(STextBlock).Text(LevelCoreCellColors::GetName(Role))
				]
			]
		];
	}
	Palette->AddSlot().Padding(8.f, 2.f, 2.f, 2.f)
	[
		SNew(SButton)
		.Text(LOCTEXT("FromPrefab", "From Prefab"))
		.ToolTipText(LOCTEXT("FromPrefabTip", "Cells under the prefab's spawn / reward points become SpawnPoint / RewardPoint (missing, Free and Walkable ones)"))
		.OnClicked_Lambda([this] { FillFromPrefab(); return FReply::Handled(); })
	];
	return Palette;
}

TSharedRef<SWidget> SLevelCoreCellsPanel::MakeGrid()
{
	constexpr float HexSize = 28.f;
	TSharedRef<SHhGridPanel> Grid = SNew(SHhGridPanel).HexSize(HexSize).HorizontalSize(2 * Radius + 1).VerticalSize(2 * Radius + 1);
	for (int32 Q = -Radius; Q <= Radius; ++Q)
	{
		for (int32 R = -Radius; R <= Radius; ++R)
		{
			const FHhAxialCoord Offset(Q, R);
			if (UHhGridFunctions::GetHexDistance(Offset, FHhAxialCoord(0, 0)) > Radius)
			{
				continue;
			}
			TSharedRef<SLevelCoreCell> Cell = SNew(SLevelCoreCell)
				.Offset(Offset)
				.Role_Lambda([this, Offset] { return GetShownRole(Offset); })
				.SlotCount_Lambda([this, Offset] { return GetSlotCount(Offset); })
				.PartFacings_Lambda([this, Offset] { return GetPartFacings(Offset); })
				.OnClicked(this, &SLevelCoreCellsPanel::HandleCellClicked);
			Cells.Add(Cell);
			Grid->AddSlot(Offset)[Cell];
		}
	}
	// The grid is as wide as 2 Radius + 1 cells and as tall as its rows.
	const FVector2D Size(UE_SQRT_3 * HexSize * (2 * Radius + 1), HexSize * (3 * Radius + 2));
	return SNew(SBox).WidthOverride(Size.X).HeightOverride(Size.Y)[Grid];
}

void SLevelCoreCellsPanel::HandleCellClicked(const FHhAxialCoord& Offset, const FKey& Button)
{
	ULevelCellsTile* Tile = Core.Get();
	if (!Tile)
	{
		return;
	}
	if (Button == EKeys::LeftMouseButton)
	{
		LevelCoreCellsEdit::Paint(*Tile, Offset, Brush);
	}
	else if (Button == EKeys::RightMouseButton)
	{
		LevelCoreCellsEdit::Erase(*Tile, Offset);
	}
}

int32 SLevelCoreCellsPanel::FillFromPrefab()
{
	ULevelCellsTile* Tile = Core.Get();
	return Tile ? LevelCoreCellsEdit::FillFromPrefab(*Tile, FLevelRoomGeometry::FromSettings()) : 0;
}

TOptional<ELevelTileCellRole> SLevelCoreCellsPanel::GetShownRole(const FHhAxialCoord& Offset) const
{
	const ULevelCellsTile* Tile = Core.Get();
	return Tile ? LevelCoreCellsEdit::GetRole(*Tile, Offset) : TOptional<ELevelTileCellRole>();
}

int32 SLevelCoreCellsPanel::GetSlotCount(const FHhAxialCoord& Offset) const
{
	const ULevelCellsTile* Tile = Core.Get();
	const UClass* Prefab = Tile ? Tile->Prefab.LoadSynchronous() : nullptr;
	if (!bSlotsCounted || CountedPrefab.Get() != Prefab)
	{
		SlotCounts.Reset();
		for (const FLevelCoreSlotCell& Group : LevelCoreSlots::GroupByCell(LevelSlots::Collect(Prefab), FLevelCell(0, 0, 0), 0, FLevelRoomGeometry::FromSettings()))
		{
			SlotCounts.Add(Group.Cell.Hex, Group.Slots.Num());
		}
		CountedPrefab = Prefab;
		bSlotsCounted = true;
	}
	const int32* Count = SlotCounts.Find(Offset);
	return Count ? *Count : 0;
}

TArray<int32> SLevelCoreCellsPanel::GetPartFacings(const FHhAxialCoord& Offset) const
{
	TArray<int32> Facings;
	if (const ULevelStructureTile* Structure = Cast<ULevelStructureTile>(Core.Get()))
	{
		for (const FLevelStructurePart& Part : Structure->Parts)
		{
			if (Part.Offset == Offset)
			{
				Facings.Add(Part.Facing);
			}
		}
	}
	return Facings;
}

#undef LOCTEXT_NAMESPACE
