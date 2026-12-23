#include "Tests/CodeStructureScan.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace CodeStructureScanPrivate
{
	using namespace CodeStructure;

	/** Index of the file -> indices of the project headers it includes. */
	using FIncludeGraph = TArray<TArray<int32>>;

	bool IsHeader(const FSourceFile& File) { return File.Path.EndsWith(TEXT(".h")); }

	TArray<FString> GetLines(const FSourceFile& File)
	{
		TArray<FString> Lines;
		File.Text.ParseIntoArrayLines(Lines, false);
		return Lines;
	}

	/** The quoted path of an #include line; empty for any other line. */
	FString GetInclude(const FString& Line)
	{
		FString Rest = Line.TrimStart();
		FString Path;
		if (!Rest.RemoveFromStart(TEXT("#include \"")) || !Rest.Split(TEXT("\""), &Path, nullptr))
		{
			return FString();
		}
		return Path;
	}

	FIncludeGraph BuildIncludeGraph(const TArray<FSourceFile>& Files)
	{
		TMultiMap<FString, int32> HeadersByName;
		for (int32 Index = 0; Index < Files.Num(); ++Index)
		{
			if (IsHeader(Files[Index]))
			{
				HeadersByName.Add(FPaths::GetCleanFilename(Files[Index].Path), Index);
			}
		}
		FIncludeGraph Graph;
		Graph.SetNum(Files.Num());
		for (int32 Index = 0; Index < Files.Num(); ++Index)
		{
			for (const FString& Line : GetLines(Files[Index]))
			{
				const FString Include = GetInclude(Line);
				TArray<int32> Candidates;
				HeadersByName.MultiFind(FPaths::GetCleanFilename(Include), Candidates);
				const int32* Header = Candidates.FindByPredicate([&](const int32 Candidate)
				{
					return Candidate != Index && Files[Candidate].Path.EndsWith(TEXT("/") + Include);
				});
				if (Header)
				{
					Graph[Index].AddUnique(*Header);
				}
			}
		}
		return Graph;
	}

	/** Depth-first search; true when Path ends with a file that is already on it. */
	bool FindCycleFrom(const FIncludeGraph& Graph, const int32 File, TArray<int32>& Path, TSet<int32>& Done)
	{
		const bool bOnPath = Path.Contains(File);
		Path.Add(File);
		if (bOnPath)
		{
			return true;
		}
		if (!Done.Contains(File))
		{
			for (const int32 Next : Graph[File])
			{
				if (FindCycleFrom(Graph, Next, Path, Done))
				{
					return true;
				}
			}
			Done.Add(File);
		}
		Path.Pop();
		return false;
	}

	/** The folder right under Public / Private; empty for a file outside such a folder. */
	FString GetSystem(const FSourceFile& File)
	{
		TArray<FString> Parts;
		File.Path.ParseIntoArray(Parts, TEXT("/"));
		const bool bInFolder = Parts.Num() > 3 && (Parts[1] == TEXT("Public") || Parts[1] == TEXT("Private"));
		return bInFolder ? Parts[2] : FString();
	}

	/** Class whose method the line starts to define; definitions stand at the start of a line, calls are indented. */
	FString GetDefinedClass(const FString& Line)
	{
		static const FRegexPattern Definition(TEXT("^(?:[^\\s(=][^(=]*[\\s&*])?([UAFS][A-Z]\\w*)(?:::~?\\w+)+\\s*\\("));
		if (Line.IsEmpty() || FChar::IsWhitespace(Line[0]) || !Line.Contains(TEXT("::")) || Line.TrimEnd().EndsWith(TEXT(";")))
		{
			return FString();
		}
		FRegexMatcher Matcher(Definition, Line);
		return Matcher.FindNext() ? Matcher.GetCaptureGroup(1) : FString();
	}
}

namespace CodeStructure
{
	TArray<FSourceFile> LoadSources()
	{
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::GameSourceDir());
		TArray<FString> Paths;
		IFileManager::Get().FindFilesRecursive(Paths, *Root, TEXT("*.h"), true, false, false);
		IFileManager::Get().FindFilesRecursive(Paths, *Root, TEXT("*.cpp"), true, false, false);
		Paths.Sort();
		TArray<FSourceFile> Files;
		for (const FString& Path : Paths)
		{
			FSourceFile& File = Files.AddDefaulted_GetRef();
			File.Path = Path;
			FPaths::MakePathRelativeTo(File.Path, *Root);
			FFileHelper::LoadFileToString(File.Text, *Path);
		}
		return Files;
	}

	bool IsTestFile(const FSourceFile& File) { return File.Path.Contains(TEXT("/Tests/")); }

	FMeasures CountLines(const TArray<FSourceFile>& Files)
	{
		FMeasures Lines;
		for (const FSourceFile& File : Files)
		{
			const TArray<FString> All = CodeStructureScanPrivate::GetLines(File);
			const bool bEndsWithNewLine = !All.IsEmpty() && All.Last().IsEmpty();
			Lines.Add(File.Path, All.Num() - (bEndsWithNewLine ? 1 : 0));
		}
		return Lines;
	}

	FMeasures CountCppFilesPerClass(const TArray<FSourceFile>& Files)
	{
		FMeasures Counts;
		for (const FSourceFile& File : Files)
		{
			if (CodeStructureScanPrivate::IsHeader(File) || IsTestFile(File))
			{
				continue;
			}
			TSet<FString> Classes;
			for (const FString& Line : CodeStructureScanPrivate::GetLines(File))
			{
				Classes.Add(CodeStructureScanPrivate::GetDefinedClass(Line));
			}
			Classes.Remove(FString());
			for (const FString& Class : Classes)
			{
				++Counts.FindOrAdd(Class);
			}
		}
		return Counts;
	}

	TArray<FString> FindIncludeCycle(const TArray<FSourceFile>& Files)
	{
		const CodeStructureScanPrivate::FIncludeGraph Graph = CodeStructureScanPrivate::BuildIncludeGraph(Files);
		TSet<int32> Done;
		for (int32 Index = 0; Index < Files.Num(); ++Index)
		{
			TArray<int32> Path;
			if (CodeStructureScanPrivate::FindCycleFrom(Graph, Index, Path, Done))
			{
				Path.RemoveAt(0, Path.Find(Path.Last()));
				TArray<FString> Names;
				Algo::Transform(Path, Names, [&Files](const int32 File) { return Files[File].Path; });
				return Names;
			}
		}
		return {};
	}

	FMeasures CountMutualIncludes(const TArray<FSourceFile>& Files)
	{
		const CodeStructureScanPrivate::FIncludeGraph Graph = CodeStructureScanPrivate::BuildIncludeGraph(Files);
		TMap<TPair<FString, FString>, int32> Includes;
		for (int32 Index = 0; Index < Files.Num(); ++Index)
		{
			const FString From = CodeStructureScanPrivate::GetSystem(Files[Index]);
			for (const int32 Header : Graph[Index])
			{
				const FString To = CodeStructureScanPrivate::GetSystem(Files[Header]);
				if (!From.IsEmpty() && !To.IsEmpty() && From != To && !IsTestFile(Files[Index]))
				{
					++Includes.FindOrAdd({From, To});
				}
			}
		}
		FMeasures Mutual;
		for (const TPair<TPair<FString, FString>, int32>& Pair : Includes)
		{
			const int32* Back = Includes.Find({Pair.Key.Value, Pair.Key.Key});
			if (Back && Pair.Key.Key < Pair.Key.Value)
			{
				Mutual.Add(Pair.Key.Key + TEXT(" <-> ") + Pair.Key.Value, FMath::Min(Pair.Value, *Back));
			}
		}
		return Mutual;
	}

	TArray<FString> FindViolations(const FMeasures& Measures, const int32 Limit, const FMeasures& Known)
	{
		TArray<FString> Violations;
		for (const TPair<FString, int32>& Measure : Measures)
		{
			const int32* Allowed = Known.Find(Measure.Key);
			if (Measure.Value > (Allowed ? *Allowed : Limit))
			{
				Violations.Add(FString::Printf(TEXT("%s has %d, at most %d allowed"), *Measure.Key, Measure.Value, Allowed ? *Allowed : Limit));
			}
		}
		for (const TPair<FString, int32>& Entry : Known)
		{
			if (Measures.FindRef(Entry.Key) <= Limit)
			{
				Violations.Add(FString::Printf(TEXT("%s is fixed, remove it from CodeStructureKnown.h"), *Entry.Key));
			}
		}
		Violations.Sort();
		return Violations;
	}
}

#endif
