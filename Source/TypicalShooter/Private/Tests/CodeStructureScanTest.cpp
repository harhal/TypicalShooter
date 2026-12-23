// The structure checks themselves, on made-up sources (CodeStructureScan.h).

#include "Misc/AutomationTest.h"
#include "Tests/CodeStructureScan.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureCountsLinesTest, "TypicalShooter.CodeStructure.Scan.CountsLines",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureCountsLinesTest::RunTest(const FString& Parameters)
{
	const CodeStructure::FMeasures Lines = CodeStructure::CountLines({{TEXT("Game/Private/A.cpp"), TEXT("one\r\n\r\nthree\r\n")}});
	TestEqual(TEXT("Empty lines count, the end of the last line does not"), Lines.FindRef(TEXT("Game/Private/A.cpp")), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureClassFilesTest, "TypicalShooter.CodeStructure.Scan.CppFilesPerClass",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureClassFilesTest::RunTest(const FString& Parameters)
{
	const CodeStructure::FMeasures Counts = CodeStructure::CountCppFilesPerClass({
		{TEXT("Game/Private/Door.cpp"), TEXT("ADoor::ADoor()\n{\n}\nvoid ADoor::Open(int32 Side)\n{\n\tFText::Format(X);\n}\n")},
		{TEXT("Game/Private/DoorLock.cpp"), TEXT("TArray<FKey> ADoor::GetKeys() const\n{\n}\n")},
		{TEXT("Game/Private/Wall.cpp"), TEXT("void AWall::Build()\n{\n\tADoor::StaticClass();\n}\nconst FName Name = FName::Make(1);\n")},
		{TEXT("Game/Private/Tests/WallTest.cpp"), TEXT("void AWall::Fake()\n{\n}\n")}});
	TestEqual(TEXT("A class defined in two files"), Counts.FindRef(TEXT("ADoor")), 2);
	TestEqual(TEXT("Calls and tests are not definitions"), Counts.FindRef(TEXT("AWall")), 1);
	TestEqual(TEXT("Only classes with definitions"), Counts.Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureCycleTest, "TypicalShooter.CodeStructure.Scan.FindsIncludeCycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureCycleTest::RunTest(const FString& Parameters)
{
	const CodeStructure::FSourceFile A{TEXT("Game/Public/Hex/A.h"), TEXT("#include \"CoreMinimal.h\"\n#include \"Hex/B.h\"\n")};
	const CodeStructure::FSourceFile B{TEXT("Game/Public/Hex/B.h"), TEXT("#include \"C.h\"\n")};
	const CodeStructure::FSourceFile Leaf{TEXT("Game/Public/C.h"), TEXT("")};
	const CodeStructure::FSourceFile Back{TEXT("Game/Public/C.h"), TEXT("#include \"Hex/A.h\"\n")};
	TestTrue(TEXT("A chain is no cycle"), CodeStructure::FindIncludeCycle({A, B, Leaf}).IsEmpty());
	const TArray<FString> Cycle = CodeStructure::FindIncludeCycle({A, B, Back});
	TestEqual(TEXT("Three headers and the first again"), Cycle.Num(), 4);
	TestTrue(TEXT("The cycle is closed"), !Cycle.IsEmpty() && Cycle[0] == Cycle.Last());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureMutualTest, "TypicalShooter.CodeStructure.Scan.MutualIncludes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureMutualTest::RunTest(const FString& Parameters)
{
	const CodeStructure::FMeasures Mutual = CodeStructure::CountMutualIncludes({
		{TEXT("Game/Public/Loot/Loot.h"), TEXT("#include \"Hex/Hex.h\"\n")},
		{TEXT("Game/Private/Loot/Loot.cpp"), TEXT("#include \"Loot/Loot.h\"\n#include \"UI/Panel.h\"\n#include \"Hex/Hex.h\"\n")},
		{TEXT("Game/Public/UI/Panel.h"), TEXT("#include \"Loot/Loot.h\"\n#include \"Item.h\"\n")},
		{TEXT("Game/Private/UI/Panel.cpp"), TEXT("#include \"Loot/Loot.h\"\n")},
		{TEXT("Game/Public/Hex/Hex.h"), TEXT("")},
		{TEXT("Game/Private/Tests/HexTest.cpp"), TEXT("#include \"Loot/Loot.h\"\n")},
		{TEXT("Game/Public/Item.h"), TEXT("#include \"UI/Panel.h\"\n")}});
	TestEqual(TEXT("One pair includes each other"), Mutual.Num(), 1);
	TestEqual(TEXT("Counted by the rarer direction"), Mutual.FindRef(TEXT("Loot <-> UI")), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureViolationsTest, "TypicalShooter.CodeStructure.Scan.KnownMayOnlyShrink",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureViolationsTest::RunTest(const FString& Parameters)
{
	auto Count = [](const int32 Measure, const CodeStructure::FMeasures& Known)
	{
		return CodeStructure::FindViolations({{TEXT("A"), Measure}}, 10, Known).Num();
	};
	TestEqual(TEXT("Within the limit"), Count(10, {}), 0);
	TestEqual(TEXT("Over the limit"), Count(11, {}), 1);
	TestEqual(TEXT("Known, not grown"), Count(15, {{TEXT("A"), 15}}), 0);
	TestEqual(TEXT("Known, shrunk"), Count(12, {{TEXT("A"), 15}}), 0);
	TestEqual(TEXT("Known, grown"), Count(16, {{TEXT("A"), 15}}), 1);
	TestEqual(TEXT("Known, fixed: to be removed from the list"), Count(9, {{TEXT("A"), 15}}), 1);
	TestEqual(TEXT("Known, gone: to be removed from the list"), Count(9, {{TEXT("B"), 15}}), 1);
	return true;
}

#endif
