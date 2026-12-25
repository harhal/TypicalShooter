#include "LevelTileEditor/SLevelCoreCellsPanel.h"

#include "EditorLook/EditorLook.h"
#include "HhGridFunctions.h"
#include "HhGridPanel.h"
#include "LevelGen/Rooms/LevelCoreSlots.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelSlots.h"
#include "LevelGen/Tiles/LevelStructureTileActor.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelTileEditor/LevelCoreCellColors.h"
#include "LevelTileEditor/LevelCoreCellsEdit.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "SLevelCoreCell.h"
#include "Styling/AppStyle.h"
#include "UI/Style/HudStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SLevelCoreCellsPanel::Construct(const FArguments& InArgs)
{
	Core = InArgs._Core;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Small))
		[
			MakePalette()
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(EditorLook::Padding(EEditorSpace::Small, EEditorSpace::None))
		[
			SNew(STextBlock)
			.Text(LevelTileEditorText::Get(ELevelTileEditorText::CellsHint))
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot().FillHeight(1.f).Padding(EditorLook::Padding(EEditorSpace::Small))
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
		Palette->AddSlot().Padding(EditorLook::Padding(EEditorSpace::Tiny))
		[
			SNew(SCheckBox)
			.Style(FAppStyle::Get(), UEditorLookSettings::Get().ToggleStyle)
			.IsChecked_Lambda([this, Role] { return Brush == Role ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this, Role](ECheckBoxState) { Brush = Role; })
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Small, EEditorSpace::Tiny))
				[
					SNew(SBox).WidthOverride(ULevelTileEditorSettings::Get().SwatchSize).HeightOverride(ULevelTileEditorSettings::Get().SwatchSize)
					[
						SNew(SBorder).BorderImage(HudStyle::WhiteBrush()).BorderBackgroundColor(LevelCoreCellColors::Get(Role))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(EditorLook::Padding(EEditorSpace::Tiny, EEditorSpace::Tiny, EEditorSpace::Medium, EEditorSpace::Tiny))
				[
					SNew(STextBlock).Text(LevelCoreCellColors::GetName(Role))
				]
			]
		];
	}
	Palette->AddSlot().Padding(EditorLook::Padding(EEditorSpace::Normal, EEditorSpace::Tiny, EEditorSpace::Tiny, EEditorSpace::Tiny))
	[
		SNew(SButton)
		.Text(LevelTileEditorText::Get(ELevelTileEditorText::FromPrefab))
		.ToolTipText(LevelTileEditorText::Get(ELevelTileEditorText::FromPrefabTip))
		.OnClicked_Lambda([this] { FillFromPrefab(); return FReply::Handled(); })
	];
	return Palette;
}

TSharedRef<SWidget> SLevelCoreCellsPanel::MakeGrid()
{
	const float HexSize = ULevelTileEditorSettings::Get().HexSize;
	const int32 Radius = ULevelTileEditorSettings::Get().CellRings;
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
	// The grid is as wide as 2 Radius + 1 cells; its rows are one and a half hex sizes apart.
	const FVector2D Size(UE_SQRT_3 * HexSize * (2 * Radius + 1), 2.f * HexSize * (1.f + Radius * (1.f + 1.f / 2.f)));
	return SNew(SBox).WidthOverride(Size.X).HeightOverride(Size.Y)[Grid];
}

void SLevelCoreCellsPanel::HandleCellClicked(const FHhAxialCoord& Offset, const FKey& Button)
{
	ALevelCellsTileActor* Tile = Core.Get();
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
	ALevelCellsTileActor* Tile = Core.Get();
	return Tile ? LevelCoreCellsEdit::FillFromPrefab(*Tile, FLevelRoomGeometry::FromSettings()) : 0;
}

TOptional<ELevelTileCellRole> SLevelCoreCellsPanel::GetShownRole(const FHhAxialCoord& Offset) const
{
	const ALevelCellsTileActor* Tile = Core.Get();
	return Tile ? LevelCoreCellsEdit::GetRole(*Tile, Offset) : TOptional<ELevelTileCellRole>();
}

int32 SLevelCoreCellsPanel::GetSlotCount(const FHhAxialCoord& Offset) const
{
	const ALevelCellsTileActor* Tile = Core.Get();
	const UClass* Prefab = Tile ? Tile->GetClass() : nullptr;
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
	if (const ALevelStructureTileActor* Structure = Cast<ALevelStructureTileActor>(Core.Get()))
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
