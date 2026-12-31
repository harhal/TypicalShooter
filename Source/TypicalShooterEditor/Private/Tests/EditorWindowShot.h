// Shots of the project's own editor windows for the tests of a rendering editor: Saved/Screenshots/WindowsEditor/<Name>.png.

#pragma once

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SWindow.h"

namespace EditorWindowShot
{
	inline void Save(FAssetEditorToolkit& Editor, const TCHAR* Name, FAutomationTestBase& Test)
	{
		const TSharedPtr<SDockTab> Owner = Editor.GetTabManager()->GetOwnerTab();
		const TSharedPtr<SWindow> Window = Owner ? Owner->GetParentWindow() : nullptr;
		TArray<FColor> Colors;
		FIntVector Size = FIntVector::ZeroValue;
		if (!Window || !FSlateApplication::Get().TakeScreenshot(Window.ToSharedRef(), Colors, Size))
		{
			Test.AddWarning(FString::Printf(TEXT("No shot of %s"), Name));
			return;
		}
		for (FColor& Color : Colors)
		{
			Color.A = 255;
		}
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Colors, Png);
		const FString Dir = FPaths::ScreenShotDir();
		IFileManager::Get().MakeDirectory(*Dir, true);
		const FString File = Dir / FString::Printf(TEXT("%s.png"), Name);
		if (FFileHelper::SaveArrayToFile(Png, *File))
		{
			Test.AddInfo(FString::Printf(TEXT("Saved %s"), *File));
		}
	}
}

#endif
