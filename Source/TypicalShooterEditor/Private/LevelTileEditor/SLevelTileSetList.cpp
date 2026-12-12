#include "SLevelTileSetList.h"

#include "LevelGen/Rooms/LevelRoomGeometry.h"
#include "LevelGen/Tiles/LevelTile.h"
#include "LevelGen/Tiles/LevelTileValidation.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"

#define LOCTEXT_NAMESPACE "LevelTileEditor"

namespace LevelTileSetListPrivate
{
	const FName RoleColumn(TEXT("Role"));
	const FName NameColumn(TEXT("Name"));
	const FName WeightColumn(TEXT("Weight"));
	const FName FiltersColumn(TEXT("Filters"));
	const FName IssuesColumn(TEXT("Issues"));

	FText DescribeFilters(const ULevelTile& Tile)
	{
		TArray<FString> Parts;
		for (const ELevelRoomKind Kind : Tile.RoomKinds)
		{
			Parts.Add(StaticEnum<ELevelRoomKind>()->GetDisplayNameTextByValue(static_cast<int64>(Kind)).ToString());
		}
		if (Tile.Layers > 0)
		{
			Parts.Add(FString::Printf(TEXT("%d layers"), Tile.Layers));
		}
		return Parts.IsEmpty() ? LOCTEXT("General", "general") : FText::FromString(FString::Join(Parts, TEXT(", ")));
	}

	/** The brush of the worst issue a tile has without measuring its prefab; none = fine. */
	const FSlateBrush* GetIssueBrush(const ULevelTile& Tile)
	{
		const TArray<FLevelTileIssue> Issues = LevelTileValidation::Check(Tile, nullptr, FLevelRoomGeometry::FromSettings());
		if (Issues.ContainsByPredicate([](const FLevelTileIssue& Issue) { return Issue.Severity == ELevelTileIssueSeverity::Error; }))
		{
			return FAppStyle::GetBrush("Icons.Error");
		}
		return Issues.IsEmpty() ? FAppStyle::GetNoBrush() : FAppStyle::GetBrush("Icons.Warning");
	}

	class STileRow : public SMultiColumnTableRow<TSharedPtr<TWeakObjectPtr<const ULevelTile>>>
	{
	public:
		SLATE_BEGIN_ARGS(STileRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& Owner, const ULevelTile* InTile)
		{
			Tile = InTile;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Padding(FMargin(2.f, 1.f)), Owner);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& Column) override
		{
			const ULevelTile* Shown = Tile.Get();
			if (!Shown)
			{
				return SNullWidget::NullWidget;
			}
			if (Column == IssuesColumn)
			{
				return SNew(SImage).Image(GetIssueBrush(*Shown));
			}
			FText Text;
			if (Column == RoleColumn)
			{
				Text = StaticEnum<ELevelTileRole>()->GetDisplayNameTextByValue(static_cast<int64>(Shown->Role));
			}
			else if (Column == NameColumn)
			{
				Text = FText::FromString(Shown->GetName());
			}
			else if (Column == WeightColumn)
			{
				Text = FText::AsNumber(Shown->Weight);
			}
			else
			{
				Text = DescribeFilters(*Shown);
			}
			return SNew(STextBlock).Text(Text);
		}

	private:
		TWeakObjectPtr<const ULevelTile> Tile;
	};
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
				OnSelected.ExecuteIfBound(Row->Get());
			}
		})
		.OnMouseButtonDoubleClick_Lambda([this](FRow Row)
		{
			if (Row)
			{
				OnOpened.ExecuteIfBound(Row->Get());
			}
		})
		.HeaderRow(SNew(SHeaderRow)
			+ SHeaderRow::Column(IssuesColumn).DefaultLabel(FText::GetEmpty()).FixedWidth(24.f)
			+ SHeaderRow::Column(RoleColumn).DefaultLabel(LOCTEXT("Role", "Role")).FillWidth(0.8f)
			+ SHeaderRow::Column(NameColumn).DefaultLabel(LOCTEXT("Name", "Tile")).FillWidth(1.4f)
			+ SHeaderRow::Column(WeightColumn).DefaultLabel(LOCTEXT("Weight", "Weight")).FillWidth(0.5f)
			+ SHeaderRow::Column(FiltersColumn).DefaultLabel(LOCTEXT("Filters", "Filters")).FillWidth(1.f))
	];
}

void SLevelTileSetList::SetTiles(const TArray<const ULevelTile*>& Tiles, const ULevelTile* Selected)
{
	Rows.Reset();
	FRow SelectedRow;
	for (const ULevelTile* Tile : Tiles)
	{
		Rows.Add(MakeShared<TWeakObjectPtr<const ULevelTile>>(Tile));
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

TSharedRef<ITableRow> SLevelTileSetList::MakeRow(FRow Row, const TSharedRef<STableViewBase>& Owner) const
{
	return SNew(LevelTileSetListPrivate::STileRow, Owner, Row->Get());
}

#undef LOCTEXT_NAMESPACE
