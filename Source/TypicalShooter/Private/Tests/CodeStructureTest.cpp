// The project's sources are small modular files (Docs/Conventions.md, "Код"). Older violations are listed in
// CodeStructureKnown.h and may only shrink.

#include "Misc/AutomationTest.h"
#include "Tests/CodeConstantsScan.h"
#include "Tests/CodeStructureKnown.h"
#include "Tests/CodeStructureScan.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace CodeStructureTest
{
	void ReportViolations(FAutomationTestBase& Test, const TCHAR* Rule, const TArray<FString>& Violations)
	{
		for (const FString& Violation : Violations)
		{
			Test.AddError(FString::Printf(TEXT("%s: %s"), Rule, *Violation));
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureFilesSmallTest, "TypicalShooter.CodeStructure.Project.FilesAreSmall",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureFilesSmallTest::RunTest(const FString& Parameters)
{
	const TArray<CodeStructure::FSourceFile> Files = CodeStructure::LoadSources();
	TestTrue(TEXT("The sources are found"), Files.Num() > 0);
	const int32 MaxLines = 400;
	CodeStructureTest::ReportViolations(*this, TEXT("Lines of a file"),
		CodeStructure::FindViolations(CodeStructure::CountLines(Files), MaxLines, CodeStructureKnown::LongFiles()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureClassInOneCppTest, "TypicalShooter.CodeStructure.Project.ClassInOneCpp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureClassInOneCppTest::RunTest(const FString& Parameters)
{
	const CodeStructure::FMeasures Counts = CodeStructure::CountCppFilesPerClass(CodeStructure::LoadSources());
	TestTrue(TEXT("Classes are found"), Counts.Num() > 0);
	CodeStructureTest::ReportViolations(*this, TEXT(".cpp files of a class"),
		CodeStructure::FindViolations(Counts, 1, CodeStructureKnown::SpreadClasses()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureNoCyclesTest, "TypicalShooter.CodeStructure.Project.NoIncludeCycles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureNoCyclesTest::RunTest(const FString& Parameters)
{
	const TArray<CodeStructure::FSourceFile> Files = CodeStructure::LoadSources();
	TestTrue(TEXT("The sources are found"), Files.Num() > 0);
	const TArray<FString> Cycle = CodeStructure::FindIncludeCycle(Files);
	TestTrue(FString::Printf(TEXT("No include cycle: %s"), *FString::Join(Cycle, TEXT(" -> "))), Cycle.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureOneWayTest, "TypicalShooter.CodeStructure.Project.SystemsDependOneWay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureOneWayTest::RunTest(const FString& Parameters)
{
	const TArray<CodeStructure::FSourceFile> Files = CodeStructure::LoadSources();
	TestTrue(TEXT("The sources are found"), Files.Num() > 0);
	CodeStructureTest::ReportViolations(*this, TEXT("Systems including each other"),
		CodeStructure::FindViolations(CodeStructure::CountMutualIncludes(Files), 0, CodeStructureKnown::MutualSystems()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCodeStructureNoConstantsTest, "TypicalShooter.CodeStructure.Project.NoConstants",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCodeStructureNoConstantsTest::RunTest(const FString& Parameters)
{
	const TArray<CodeStructure::FSourceFile> Files = CodeStructure::LoadSources();
	TestTrue(TEXT("The sources are found"), Files.Num() > 0);
	CodeStructureTest::ReportViolations(*this, TEXT("Constant numbers and strings of a folder"),
		CodeStructure::FindViolations(CodeConstants::CountPerFolder(Files), 0, CodeStructureKnown::Constants()));
	return true;
}

#endif
