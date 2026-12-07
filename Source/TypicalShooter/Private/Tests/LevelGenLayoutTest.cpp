// Tests for the level layout generator steps (LevelGeneration R5-R12).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HhGridFunctions.h"
#include "LevelGen/LevelLayoutPoints.h"
#include "LevelGen/LevelShapeParams.h"

namespace LevelGenLayoutTest
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
	const FHhAxialCoord Origin(0, 0);

	int32 Distance(const FHhAxialCoord& A, const FHhAxialCoord& B) { return UHhGridFunctions::GetHexDistance(A, B); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenRegionTest, "TypicalShooter.LevelGen.Layout.Region", LevelGenLayoutTest::Flags)
bool FLevelGenRegionTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenLayoutTest;
	const TArray<FHhAxialCoord> Region = LevelLayout::MakeRegion(2);
	TestEqual(TEXT("Radius 2 has 19 tiles"), Region.Num(), 19);
	TestEqual(TEXT("Tiles are unique"), TSet<FHhAxialCoord>(Region).Num(), Region.Num());
	TestTrue(TEXT("Every tile within the radius"), Region.FindByPredicate([](const FHhAxialCoord& Tile) { return Distance(Tile, Origin) > 2; }) == nullptr);

	const TArray<FHhAxialCoord> Border = LevelLayout::MakeBorder(2);
	TestEqual(TEXT("Radius 2 border has 12 tiles"), Border.Num(), 12);
	TestTrue(TEXT("Border tiles are at the radius"), Border.FindByPredicate([](const FHhAxialCoord& Tile) { return Distance(Tile, Origin) != 2; }) == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenEntranceAndExitsTest, "TypicalShooter.LevelGen.Layout.EntranceAndExits", LevelGenLayoutTest::Flags)
bool FLevelGenEntranceAndExitsTest::RunTest(const FString& Parameters)
{
	using namespace LevelGenLayoutTest;
	FLevelShapeParams Params;
	Params.Radius = 6;
	Params.ExitCount = 3;
	Params.MinExitDistance = 5;

	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		FRandomStream Random(Seed);
		FLevelPoints Points;
		if (!TestTrue(FString::Printf(TEXT("Seed %d: points picked"), Seed), LevelLayout::PickPoints(Params, Random, Points)))
		{
			continue;
		}
		TestEqual(FString::Printf(TEXT("Seed %d: entrance on the border"), Seed), Distance(Points.Entrance, Origin), Params.Radius);
		TestEqual(FString::Printf(TEXT("Seed %d: exit count"), Seed), Points.Exits.Num(), Params.ExitCount);
		for (int32 Index = 0; Index < Points.Exits.Num(); ++Index)
		{
			const FHhAxialCoord& Exit = Points.Exits[Index];
			TestEqual(FString::Printf(TEXT("Seed %d: exit %d on the border"), Seed, Index), Distance(Exit, Origin), Params.Radius);
			TestTrue(FString::Printf(TEXT("Seed %d: exit %d far from the entrance"), Seed, Index), Distance(Exit, Points.Entrance) >= Params.MinExitDistance);
			for (int32 Other = Index + 1; Other < Points.Exits.Num(); ++Other)
			{
				TestTrue(FString::Printf(TEXT("Seed %d: exits %d and %d apart"), Seed, Index, Other), Distance(Exit, Points.Exits[Other]) >= Params.MinExitDistance);
			}
		}

		FRandomStream Again(Seed);
		FLevelPoints Repeated;
		LevelLayout::PickPoints(Params, Again, Repeated);
		TestTrue(FString::Printf(TEXT("Seed %d: same seed, same points"), Seed), Repeated.Entrance == Points.Entrance && Repeated.Exits == Points.Exits);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelGenImpossibleExitsTest, "TypicalShooter.LevelGen.Layout.ImpossibleExits", LevelGenLayoutTest::Flags)
bool FLevelGenImpossibleExitsTest::RunTest(const FString& Parameters)
{
	FLevelShapeParams Params;
	Params.Radius = 1;
	Params.ExitCount = 4;
	Params.MinExitDistance = 3;
	FRandomStream Random(7);
	FLevelPoints Points;
	TestFalse(TEXT("Exits cannot be 3 apart in a radius 1 hex"), LevelLayout::PickPoints(Params, Random, Points));
	return true;
}

#endif
