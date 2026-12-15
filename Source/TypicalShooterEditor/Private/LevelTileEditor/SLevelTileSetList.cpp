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
	const FName ProbabilityColumn(TEXT("Probability"));
	const FName FiltersColumn(TEXT("Filters"));
	const FName IssuesColumn(TEXT("Issues"));

	FText DescribeFilters(const ULevelTile& Tile)
	{
		TArray<FString> Parts;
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

	class STileRow : public SMultiColumnTableRow<TSharedPtr<SLevelTileSetList::FTileRow>>
	{
	public:
		SLATE_BEGIN_ARGS(STileRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& Owner, TSharedPtr<SLevelTileSetList::FTileRow> InRow)
		{
			Row = InRow;
			SMultiColumnTableRow::Construct(FSuperRowType::FArguments().Padding(FMargin(2.f, 1.f)), Owner);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& Column) override
		{
			const ULevelTile* Shown = Row->Tile.Get();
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
				Text = StaticEnum<ELevelTileRole>()->GetDisplayNameTextByValue(static_cast<int64>(Row->Role));
			}
			else if (Column == NameColumn)
			{
				Text = FText::FromString(Shown->GetName());
			}
			else if (Column == WeightColumn)
			{
				Text = FText::AsNumber(Row->Weight);
			}
			else if (Column == ProbabilityColumn)
			{
				Text = FText::AsPercent(Row->Probability);
			}
			else
			{
				Text = DescribeFilters(*Shown);
			}
			return SNew(STextBlock).Text(Text);
		}

	private:
		TSharedPtr<SLevelTileSetList::FTileRow> Row;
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
		.HeaderRow(SNew(SHeaderRow)
			+ SHeaderRow::Column(IssuesColumn).DefaultLabel(FText::GetEmpty()).FixedWidth(24.f)
			+ SHeaderRow::Column(RoleColumn).DefaultLabel(LOCTEXT("Role", "Role")).FillWidth(0.8f)
			+ SHeaderRow::Column(NameColumn).DefaultLabel(LOCTEXT("Name", "Tile")).FillWidth(1.4f)
			+ SHeaderRow::Column(WeightColumn).DefaultLabel(LOCTEXT("Weight", "Weight")).FillWidth(0.5f)
			+ SHeaderRow::Column(ProbabilityColumn).DefaultLabel(LOCTEXT("Probability", "Chance")).FillWidth(0.6f)
			+ SHeaderRow::Column(FiltersColumn).DefaultLabel(LOCTEXT("Filters", "Filters")).FillWidth(1.f))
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
		float TotalWeight = 0.f;
		for (const FLevelTileSetEntry& Entry : Role.Entries)
		{
			if (Entry.Tile && Entry.Weight > 0.f)
			{
				TotalWeight += Entry.Weight;
			}
		}
		for (const FLevelTileSetEntry& Entry : Role.Entries)
		{
			FRow Row = MakeShared<FTileRow>();
			Row->Tile = Entry.Tile;
			Row->Role = Role.Role;
			Row->Weight = Entry.Weight;
			Row->Probability = Entry.Tile && Entry.Weight > 0.f && TotalWeight > 0.f ? Entry.Weight / TotalWeight : 0.f;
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

#undef LOCTEXT_NAMESPACE
