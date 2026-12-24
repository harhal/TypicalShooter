#include "SLevelTileSetList.h"

#include "EditorLook/EditorLook.h"
#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"

namespace LevelTileSetListPrivate
{
	FName GetColumnId(const ELevelTileEditorColumn Column) { return LevelTileEditorWindows::GetId(Column); }

	/** The brush of the worst issue a tile has without measuring its prefab; none = fine. */
	const FSlateBrush* GetIssueBrush(const ULevelTile& Tile)
	{
		const TArray<FLevelTileIssue> Issues = LevelTileValidation::Check(Tile, nullptr, FLevelRoomGeometry::FromSettings());
		if (Issues.ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }))
		{
			return EditorLook::GetBrush(EEditorIcon::Error);
		}
		return Issues.IsEmpty() ? FAppStyle::GetNoBrush() : EditorLook::GetBrush(EEditorIcon::Warning);
	}

	class STileRow : public SMultiColumnTableRow<TSharedPtr<SLevelTileSetList::FTileRow>>
	{
	public:
		SLATE_BEGIN_ARGS(STileRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& Owner, TSharedPtr<SLevelTileSetList::FTileRow> InRow)
		{
			Row = InRow;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Padding(EditorLook::Padding(EEditorSpace::Tiny)), Owner);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& Column) override
		{
			const ULevelTile* Shown = Row->Tile.Get();
			if (!Shown)
			{
				return SNullWidget::NullWidget;
			}
			if (Column == GetColumnId(ELevelTileEditorColumn::Issues))
			{
				return SNew(SImage).Image(GetIssueBrush(*Shown));
			}
			FText Text;
			if (Column == GetColumnId(ELevelTileEditorColumn::Role))
			{
				Text = StaticEnum<ELevelTileRole>()->GetDisplayNameTextByValue(static_cast<int64>(Row->Role));
			}
			else if (Column == GetColumnId(ELevelTileEditorColumn::Name))
			{
				Text = FText::FromString(Shown->GetName());
			}
			else if (Column == GetColumnId(ELevelTileEditorColumn::Weight))
			{
				Text = FText::AsNumber(Row->Weight);
			}
			else
			{
				Text = FText::AsPercent(Row->Probability);
			}
			return SNew(STextBlock).Text(Text);
		}

	private:
		TSharedPtr<SLevelTileSetList::FTileRow> Row;
	};

	TSharedRef<SHeaderRow> MakeHeader()
	{
		const TSharedRef<SHeaderRow> Header = SNew(SHeaderRow);
		for (const TPair<ELevelTileEditorColumn, FLevelTileEditorColumn>& Column : ULevelTileEditorSettings::Get().Columns)
		{
			SHeaderRow::FColumn::FArguments Arguments = SHeaderRow::Column(GetColumnId(Column.Key)).DefaultLabel(Column.Value.Title);
			// The icons of the issues need no more room in a wider window.
			Column.Key == ELevelTileEditorColumn::Issues ? Arguments.FixedWidth(Column.Value.Width) : Arguments.FillWidth(Column.Value.Width);
			Header->AddColumn(Arguments);
		}
		return Header;
	}
}

void SLevelTileSetList::Construct(const FArguments& InArgs)
{
	using namespace LevelTileSetListPrivate;
	OnSelected = InArgs._OnSelected;
	OnOpened = InArgs._OnOpened;
	ChildSlot
	[
		SAssignNew(List, SListView<FRow>)
		.ListItemsSource(&Rows)
		.SelectionMode(ESelectionMode::Single)
		.OnGenerateRow(this, &SLevelTileSetList::MakeRow)
		.OnSelectionChanged_Lambda([this](FRow Row, ESelectInfo::Type Info)
		{
			if (Info != ESelectInfo::Direct && Row)
			{
				OnSelected.ExecuteIfBound(Row->Tile.Get());
			}
		})
		.OnMouseButtonDoubleClick_Lambda([this](FRow Row)
		{
			if (Row)
			{
				OnOpened.ExecuteIfBound(Row->Tile.Get());
			}
		})
		.HeaderRow(MakeHeader())
	];
}

void SLevelTileSetList::SetTiles(const TArray<const ULevelTile*>& Tiles, const ULevelTile* Selected)
{
	Rows.Reset();
	FRow SelectedRow;
	for (const ULevelTile* Tile : Tiles)
	{
		FRow Row = MakeShared<FTileRow>();
		Row->Tile = Tile;
		Row->Role = Tile ? Tile->Role : ELevelTileRole::Floor;
		Row->Weight = Tile ? 1.f : 0.f;
		const int32 RoleCount = Tiles.FilterByPredicate([Tile](const ULevelTile* Candidate) { return Candidate && Tile && Candidate->Role == Tile->Role; }).Num();
		Row->Probability = Tile && RoleCount > 0 ? 1.f / RoleCount : 0.f;
		Rows.Add(Row);
		if (Tile == Selected)
		{
			SelectedRow = Rows.Last();
		}
	}
	List->RebuildList();
	if (SelectedRow)
	{
		List->SetSelection(SelectedRow, ESelectInfo::Direct);
	}
}

void SLevelTileSetList::SetRoles(const TArray<FLevelTileSetRole>& Roles, const ULevelTile* Selected)
{
	Rows.Reset();
	FRow SelectedRow;
	for (const FLevelTileSetRole& Role : Roles)
	{
		for (int32 Index = 0; Index < Role.Entries.Num(); ++Index)
		{
			const FLevelTileSetEntry& Entry = Role.Entries[Index];
			FRow Row = MakeShared<FTileRow>();
			Row->Tile = Entry.Tile;
			Row->Role = Role.Role;
			Row->Weight = Entry.Weight;
			Row->Probability = Role.GetChance(Index);
			Rows.Add(Row);
			if (Entry.Tile == Selected)
			{
				SelectedRow = Row;
			}
		}
	}
	List->RebuildList();
	if (SelectedRow)
	{
		List->SetSelection(SelectedRow, ESelectInfo::Direct);
	}
}

TSharedRef<ITableRow> SLevelTileSetList::MakeRow(FRow Row, const TSharedRef<STableViewBase>& Owner) const
{
	return SNew(LevelTileSetListPrivate::STileRow, Owner, Row);
}
