#include "Tests/CodeConstantsScan.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/Paths.h"

namespace CodeConstantsScanPrivate
{
	/** Macros and calls whose arguments the engine needs in code, or that only speak to the developer. */
	bool IsAllowedCall(const FString& Name)
	{
		static const TSet<FString> Names = {
			TEXT("UPROPERTY"), TEXT("UCLASS"), TEXT("USTRUCT"), TEXT("UENUM"), TEXT("UFUNCTION"), TEXT("UMETA"), TEXT("UINTERFACE"), TEXT("UPARAM"),
			TEXT("IMPLEMENT_PRIMARY_GAME_MODULE"), TEXT("IMPLEMENT_MODULE"), TEXT("LoadModuleChecked"), TEXT("GetModulePtr"), TEXT("HasMetaData"), TEXT("CreateDefaultSubobject"), TEXT("SetDefaultSubobjectClass"), TEXT("CreateOptionalDefaultSubobject"), TEXT("CreateEditorOnlyDefaultSubobject"), TEXT("DoNotCreateDefaultSubobject"),
			TEXT("UE_DEFINE_GAMEPLAY_TAG"), TEXT("UE_DEFINE_GAMEPLAY_TAG_COMMENT"), TEXT("UE_DEFINE_GAMEPLAY_TAG_STATIC"),
			TEXT("TAutoConsoleVariable"), TEXT("FAutoConsoleVariable"), TEXT("FAutoConsoleVariableRef"), TEXT("FAutoConsoleCommand"),
			TEXT("FAutoConsoleCommandWithWorld"), TEXT("FAutoConsoleCommandWithWorldAndArgs"),
			TEXT("UE_LOG"), TEXT("UE_LOGFMT"), TEXT("UE_CLOG"), TEXT("UE_VLOG"), TEXT("static_assert"), TEXT("checkf"), TEXT("check"), TEXT("verify"),
			TEXT("verifyf"), TEXT("ensure"), TEXT("ensureMsgf"), TEXT("ensureAlways"), TEXT("ensureAlwaysMsgf"),
			TEXT("AddError"), TEXT("AddWarning"), // of FDataValidationContext
			TEXT("PROBLEM_TEXT")};
		return Names.Contains(Name);
	}

	/** Reads a source text from the start to the end once, collecting its constants. */
	class FScanner
	{
	public:
		explicit FScanner(const FString& InText) : Text(InText) {}

		TArray<FString> Run()
		{
			while (Pos < Text.Len())
			{
				Step();
			}
			return MoveTemp(Constants);
		}

	private:
		TCHAR At(const int32 Index) const { return Text.IsValidIndex(Index) ? Text[Index] : TEXT('\0'); }
		static bool IsNameChar(const TCHAR Char) { return FChar::IsAlnum(Char) || Char == TEXT('_'); }

		void Step()
		{
			const TCHAR Char = At(Pos);
			if (Char == TEXT('/') && (At(Pos + 1) == TEXT('/') || At(Pos + 1) == TEXT('*')))
			{
				SkipComment();
			}
			else if (Char == TEXT('#') && bLineStart)
			{
				SkipDirective();
			}
			else if (Char == TEXT('"') || Char == TEXT('\''))
			{
				ReadString(Char);
			}
			else if (FChar::IsDigit(Char) || (Char == TEXT('.') && FChar::IsDigit(At(Pos + 1))))
			{
				ReadNumber();
			}
			else if (IsNameChar(Char))
			{
				ReadName();
			}
			else
			{
				bLineStart = Char == TEXT('\n') || (bLineStart && FChar::IsWhitespace(Char));
				AddCode(Char);
				++Pos;
			}
		}

		/** Remembers the code before the position, without spaces and comments. */
		void AddCode(const TCHAR Char)
		{
			if (!FChar::IsWhitespace(Char))
			{
				Code.AppendChar(Char);
			}
		}

		void SkipComment()
		{
			const bool bLine = At(Pos + 1) == TEXT('/');
			const int32 End = Text.Find(bLine ? TEXT("\n") : TEXT("*/"), ESearchCase::CaseSensitive, ESearchDir::FromStart, Pos + 2);
			Pos = End == INDEX_NONE ? Text.Len() : End + (bLine ? 0 : 2);
		}

		void SkipDirective()
		{
			while (Pos < Text.Len() && At(Pos) != TEXT('\n'))
			{
				const bool bContinued = At(Pos) == TEXT('\\') && (At(Pos + 1) == TEXT('\n') || At(Pos + 1) == TEXT('\r'));
				Pos += bContinued ? (At(Pos + 1) == TEXT('\r') ? 3 : 2) : 1;
			}
		}

		void ReadString(const TCHAR Quote)
		{
			const int32 Start = Pos++;
			while (Pos < Text.Len() && At(Pos) != Quote && At(Pos) != TEXT('\n'))
			{
				Pos += At(Pos) == TEXT('\\') ? 2 : 1;
			}
			++Pos;
			if (Pos - Start > 2)
			{
				AddConstant(Text.Mid(Start, Pos - Start));
			}
			AddCode(Quote);
		}

		void ReadNumber()
		{
			const int32 Start = Pos;
			while (IsNameChar(At(Pos)) || At(Pos) == TEXT('.') || (At(Pos) == TEXT('\'') && IsNameChar(At(Pos + 1))) || IsExponentSign(Start))
			{
				++Pos;
			}
			const FString Number = Text.Mid(Start, Pos - Start);
			if (!IsAllowedNumber(Number))
			{
				AddConstant(Number);
			}
			Code += Number;
			bLineStart = false;
		}

		bool IsExponentSign(const int32 Start) const
		{
			const bool bHex = At(Start + 1) == TEXT('x') || At(Start + 1) == TEXT('X');
			return !bHex && (At(Pos) == TEXT('-') || At(Pos) == TEXT('+')) && (At(Pos - 1) == TEXT('e') || At(Pos - 1) == TEXT('E'));
		}

		/** Neutral 0 and 1; halves, doubles and turns as factors, the root of three of a hex. */
		bool IsAllowedNumber(const FString& Number) const
		{
			const bool bHex = Number.StartsWith(TEXT("0x"));
			const FString Digits = Number.Replace(TEXT("'"), TEXT(""));
			const double Value = bHex ? static_cast<double>(FParse::HexNumber64(*Digits)) : FCString::Atod(*Digits);
			if (Value == 0.0 || Value == 1.0)
			{
				return true;
			}
			if (Value == 3.0)
			{
				return Code.EndsWith(TEXT("Sqrt("), ESearchCase::CaseSensitive);
			}
			return (Value == 2.0 || Value == 0.5 || Value == 180.0 || Value == 360.0) && IsFactor();
		}

		/** The number that was just read stands next to * or /. */
		bool IsFactor() const
		{
			int32 Next = Pos;
			while (FChar::IsWhitespace(At(Next)))
			{
				++Next;
			}
			const bool bComment = At(Next) == TEXT('/') && (At(Next + 1) == TEXT('/') || At(Next + 1) == TEXT('*'));
			const bool bBefore = Code.EndsWith(TEXT("*")) || Code.EndsWith(TEXT("/")) || Code.EndsWith(TEXT("*=")) || Code.EndsWith(TEXT("/="));
			return bBefore || (!bComment && (At(Next) == TEXT('*') || At(Next) == TEXT('/')));
		}

		void ReadName()
		{
			const int32 Start = Pos;
			while (IsNameChar(At(Pos)))
			{
				++Pos;
			}
			const FString Name = Text.Mid(Start, Pos - Start);
			Code += Name;
			bLineStart = false;
			if (IsAllowedCall(Name))
			{
				SkipArguments();
			}
		}

		/** Skips "(...)" after an allowed name, past template arguments and a variable's name; nothing if there is none. */
		void SkipArguments()
		{
			int32 Open = Pos;
			while (IsNameChar(At(Open)) || FChar::IsWhitespace(At(Open)) || FString(TEXT("<>:*,")).Contains(FString::Chr(At(Open))))
			{
				++Open;
			}
			if (At(Open) != TEXT('('))
			{
				return;
			}
			const int32 Found = Constants.Num();
			int32 Depth = 0;
			Pos = Open;
			do
			{
				Depth += At(Pos) == TEXT('(') ? 1 : At(Pos) == TEXT(')') ? -1 : 0;
				Step();
			}
			while (Depth > 0 && Pos < Text.Len());
			Constants.SetNum(Found);
		}

		void AddConstant(const FString& Constant)
		{
			Constants.Add(Constant);
			bLineStart = false;
		}

		const FString& Text;
		int32 Pos = 0;
		bool bLineStart = true;
		FString Code;
		TArray<FString> Constants;
	};

	FString GetFolder(const FString& Path)
	{
		TArray<FString> Parts;
		FPaths::GetPath(Path).ParseIntoArray(Parts, TEXT("/"));
		Parts.RemoveAll([](const FString& Part) { return Part == TEXT("Public") || Part == TEXT("Private"); });
		return FString::Join(Parts, TEXT("/"));
	}
}

namespace CodeConstants
{
	TArray<FString> Find(const FString& Text)
	{
		return CodeConstantsScanPrivate::FScanner(Text).Run();
	}

	CodeStructure::FMeasures CountPerFolder(const TArray<CodeStructure::FSourceFile>& Files)
	{
		CodeStructure::FMeasures Counts;
		for (const CodeStructure::FSourceFile& File : Files)
		{
			const int32 Count = CodeStructure::IsTestFile(File) ? 0 : Find(File.Text).Num();
			if (Count > 0)
			{
				Counts.FindOrAdd(CodeConstantsScanPrivate::GetFolder(File.Path)) += Count;
			}
		}
		return Counts;
	}
}

#endif
