#include "BalanceLab/BalanceCsv.h"

#include "BalanceLab/BalanceKillTable.h"
#include "BalanceLab/BalanceLabLookSettings.h"
#include "BalanceLab/BalanceLabModel.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace BalanceCsvPrivate
{
	FString Quote(const FString& Cell)
	{
		const FString& Mark = UBalanceLabLookSettings::Get().CsvQuote;
		return Mark + Cell.Replace(*Mark, *(Mark + Mark)) + Mark;
	}

	FString Number(const TOptional<float>& Value)
	{
		return Value.IsSet() ? FString::SanitizeFloat(*Value) : FString();
	}

	FString Line(const TArray<FString>& Cells)
	{
		return FString::Join(Cells, *UBalanceLabLookSettings::Get().CsvSeparator) + LINE_TERMINATOR;
	}

	void AddKills(TArray<FString>& Cells, const TOptional<FBalanceShotsToKill>& Shots, const TOptional<FBalanceTimeToKill>& Time)
	{
		Cells.Add(Shots ? FString::FromInt(Shots->WithoutCrits) : FString());
		Cells.Add(Shots ? FString::SanitizeFloat(Shots->Average) : FString());
		Cells.Add(Shots ? FString::FromInt(Shots->WorstTail) : FString());
		Cells.Add(Time ? FString::SanitizeFloat(Time->Average) : FString());
	}
}

FString BalanceCsv::MakeCurves(const FBalanceLabModel& Model)
{
	using namespace BalanceCsvPrivate;
	TArray<const FBalanceLabSetup*> Setups = { &Model.GetCurrent() };
	for (const FBalanceLabSetup& Setup : Model.GetRemembered())
	{
		Setups.Add(&Setup);
	}
	TArray<FString> Header = { Quote(BalanceAxes::Get(Model.GetAxis()).Name.ToString()) };
	const FText Measure = BalanceAxes::GetName(Model.GetMeasure());
	for (const FBalanceLabSetup* Setup : Setups)
	{
		Header.Add(Quote(FText::Format(BalanceText::Get(EBalanceText::SetupRow), Setup->Name, Measure).ToString()));
	}
	const TArray<FBalanceSpreadPoint>& Spread = Model.GetSpread();
	if (!Spread.IsEmpty())
	{
		Header.Append(UBalanceLabLookSettings::Get().SpreadColumns);
	}
	FString Csv = Line(Header);
	for (int32 Point = 0; Point < Setups[0]->Curve.Num(); ++Point)
	{
		TArray<FString> Cells = { FString::SanitizeFloat(Setups[0]->Curve[Point].X) };
		for (const FBalanceLabSetup* Setup : Setups)
		{
			Cells.Add(Number(Setup->Values[Point]));
		}
		if (!Spread.IsEmpty())
		{
			// Only some points of the axis have a spread.
			const float X = Setups[0]->Curve[Point].X;
			const FBalanceSpreadPoint* Random = Spread.FindByPredicate([X](const FBalanceSpreadPoint& Other) { return Other.X == X; });
			Cells.Append({ Number(Random ? Random->Low : TOptional<float>()), Number(Random ? Random->Median : TOptional<float>()),
				Number(Random ? Random->High : TOptional<float>()) });
		}
		Csv += Line(Cells);
	}
	return Csv;
}

FString BalanceCsv::MakeKills(const TConstArrayView<FBalanceKillRow> Rows)
{
	using namespace BalanceCsvPrivate;
	FString Csv = Line(UBalanceLabLookSettings::Get().KillColumns);
	for (const FBalanceKillRow& Row : Rows)
	{
		TArray<FString> Cells = { Quote(Row.Enemy.ToString()), FString::SanitizeFloat(Row.Health) };
		AddKills(Cells, Row.Body, Row.BodyTime);
		AddKills(Cells, Row.Head, Row.HeadTime);
		Cells.Add(Row.Grenades ? FString::FromInt(*Row.Grenades) : FString());
		Csv += Line(Cells);
	}
	return Csv;
}

FString BalanceCsv::Save(const FBalanceLabModel& Model)
{
	const UBalanceLabLookSettings& Look = UBalanceLabLookSettings::Get();
	const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / Look.CsvFolder);
	const FString Time = FDateTime::Now().ToString();
	const bool bSaved = FFileHelper::SaveStringToFile(MakeCurves(Model), *(Folder / Time + Look.CurvesFileSuffix), FFileHelper::EEncodingOptions::ForceUTF8)
		&& FFileHelper::SaveStringToFile(MakeKills(Model.GetKills()), *(Folder / Time + Look.KillsFileSuffix), FFileHelper::EEncodingOptions::ForceUTF8);
	return bSaved ? Folder : FString();
}
