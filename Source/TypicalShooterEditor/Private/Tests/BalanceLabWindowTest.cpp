// The balance lab's window (BalanceLab R0c): the aim sliders move the curve, the chart places its points.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "BalanceLab/SBalanceCurveChart.h"
#include "BalanceLab/SBalanceLabWindow.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Tests/ShootingTestFixture.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/SWindow.h"

namespace BalanceLabWindowTest
{
	float GetTotalDamage(const FBalanceLabModel& Model)
	{
		float Total = 0.f;
		for (const FBalanceCurvePoint& Point : Model.GetCurve())
		{
			Total += Point.Result.Damage;
		}
		return Total;
	}

	/** Bound values are read once per layout pass, which a widget outside a window does not get by itself. */
	float GetShownValue(SSlider& Slider)
	{
		Slider.MarkPrepassAsDirty();
		Slider.SlatePrepass(1.f);
		return Slider.GetValue();
	}

	void SaveShot(const TSharedRef<SWindow>& Window, FAutomationTestBase& Test)
	{
		TArray<FColor> Colors;
		FIntVector Size = FIntVector::ZeroValue;
		if (!FSlateApplication::Get().TakeScreenshot(Window, Colors, Size))
		{
			Test.AddWarning(TEXT("No shot of the balance lab"));
			return;
		}
		for (FColor& Color : Colors)
		{
			Color.A = 255;
		}
		TArray64<uint8> Png;
		FImageUtils::PNGCompressImageArray(Size.X, Size.Y, Colors, Png);
		IFileManager::Get().MakeDirectory(*FPaths::ScreenShotDir(), true);
		FFileHelper::SaveArrayToFile(Png, *(FPaths::ScreenShotDir() / TEXT("BalanceLab.png")));
	}

	void FindSliders(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SSlider>>& Sliders)
	{
		if (Widget->GetType() == TEXT("SSlider"))
		{
			Sliders.Add(StaticCastSharedRef<SSlider>(Widget));
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			FindSliders(Children->GetChildAt(Index), Sliders);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabWindowAimTest, "TypicalShooter.BalanceLab.Window.Aim", ShootingTest::Flags)
bool FBalanceLabWindowAimTest::RunTest(const FString& Parameters)
{
	using namespace BalanceLabWindowTest;
	FBalanceLabModel Model;
	int32 Changes = 0;
	Model.GetChangedDelegate().AddLambda([&Changes] { ++Changes; });
	if (!TestTrue(TEXT("There is a curve at once"), Model.GetCurve().Num() > 10))
	{
		return false;
	}
	TestEqual(TEXT("... up to the last level"), Model.GetCurve().Last().X, static_cast<float>(FBalanceLabModel::MaxLevel));
	if (const FBalanceLimit& Limit = Model.GetLimit(); Limit.Crossing.IsSet())
	{
		const int32 Held = FMath::FloorToInt32(*Limit.Crossing) - FBalanceLabModel::MinLevel;
		TestTrue(TEXT("The told level is survived"), Model.GetCurve()[Held].Result.Damage < Model.GetPlayerHealth());
		TestTrue(TEXT("... the next one is not"), Model.GetCurve()[Held + 1].Result.Damage >= Model.GetPlayerHealth());
	}
	Model.SetAccuracy(0.3f);
	Model.SetHeadShare(0.f);
	const float Poor = GetTotalDamage(Model);
	Model.SetAccuracy(0.8f);
	const float Accurate = GetTotalDamage(Model);
	const double Start = FPlatformTime::Seconds();
	Model.SetHeadShare(0.6f);
	AddInfo(FString::Printf(TEXT("One recalculation: %.0f ms"), (FPlatformTime::Seconds() - Start) * 1000.0));
	TestTrue(TEXT("A better aim costs less health"), Accurate < Poor);
	TestTrue(TEXT("More headshots cost even less"), GetTotalDamage(Model) < Accurate);
	TestEqual(TEXT("Every change recalculates"), Changes, 4);
	Model.SetHeadShare(0.6f);
	TestEqual(TEXT("The same value does not"), Changes, 4);
	Model.SetAccuracy(7.f);
	TestEqual(TEXT("At most every shot hits"), Model.GetAccuracy(), 1.f);
	TestFalse(TEXT("The limit is told in words"), Model.GetSummary().IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabWindowSlidersTest, "TypicalShooter.BalanceLab.Window.Sliders", ShootingTest::Flags)
bool FBalanceLabWindowSlidersTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SBalanceLabWindow> Window = SNew(SBalanceLabWindow);
	Window->SlatePrepass(1.f);
	TArray<TSharedRef<SSlider>> Sliders;
	BalanceLabWindowTest::FindSliders(Window, Sliders);
	if (!TestEqual(TEXT("Accuracy and headshots"), Sliders.Num(), 2))
	{
		return false;
	}
	Window->GetModel().SetAccuracy(0.7f);
	Window->GetModel().SetHeadShare(0.1f);
	TestEqual(TEXT("The first shows the accuracy"), BalanceLabWindowTest::GetShownValue(*Sliders[0]), 0.7f, 0.001f);
	TestEqual(TEXT("The second shows the headshots"), BalanceLabWindowTest::GetShownValue(*Sliders[1]), 0.1f, 0.001f);
	const FVector2f Click(180.f, 8.f);
	const FPointerEvent Press(0, Click, Click, TSet<FKey>({EKeys::LeftMouseButton}), EKeys::LeftMouseButton, 0.f, FModifierKeysState());
	Sliders[0]->OnMouseButtonDown(FGeometry::MakeRoot(FVector2f(200.f, 16.f), FSlateLayoutTransform()), Press);
	const float Clicked = Window->GetModel().GetAccuracy();
	TestTrue(TEXT("A click near its end raises the accuracy"), Clicked > 0.8f && Clicked < 1.f);
	TestEqual(TEXT("... to a whole percent"), Clicked * 100.f, FMath::RoundToFloat(Clicked * 100.f), 0.001f);
	TestEqual(TEXT("... and only it"), Window->GetModel().GetHeadShare(), 0.1f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabWindowChartScaleTest, "TypicalShooter.BalanceLab.Window.ChartScale", ShootingTest::Flags)
bool FBalanceLabWindowChartScaleTest::RunTest(const FString& Parameters)
{
	FBalanceChartScale Scale;
	Scale.Origin = FVector2f(10.f, 20.f);
	Scale.Size = FVector2f(100.f, 200.f);
	Scale.MinX = 1.f;
	Scale.MaxX = 51.f;
	Scale.MaxY = 250.f;
	TestTrue(TEXT("Zero is at the bottom left"), Scale.ToLocal(1.f, 0.f).Equals(FVector2f(10.f, 220.f)));
	TestTrue(TEXT("The top right corner"), Scale.ToLocal(51.f, 250.f).Equals(FVector2f(110.f, 20.f)));
	TestEqual(TEXT("Back from pixels"), Scale.ToX(60.f), 26.f, 0.001f);
	return true;
}

// Opens the tab; a rendering editor saves Saved/Screenshots/WindowsEditor/BalanceLab.png.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBalanceLabWindowTabTest, "TypicalShooter.BalanceLab.Window.Tab", ShootingTest::Flags)
bool FBalanceLabWindowTabTest::RunTest(const FString& Parameters)
{
	const FTabId TabId(TEXT("BalanceLab"));
	const bool bWasOpen = FGlobalTabmanager::Get()->FindExistingLiveTab(TabId).IsValid();
	BalanceLabTab::Open();
	const TSharedPtr<SDockTab> Tab = FGlobalTabmanager::Get()->FindExistingLiveTab(TabId);
	if (!TestTrue(TEXT("The tab is open"), Tab.IsValid()))
	{
		return false;
	}
	TestEqual(TEXT("... with the balance lab"), Tab->GetContent()->GetType(), FName(TEXT("SBalanceLabWindow")));
	const TWeakPtr<SDockTab> WeakTab = Tab;
	if (FApp::CanEverRender())
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, WeakTab]
		{
			const TSharedPtr<SDockTab> Shown = WeakTab.Pin();
			const TSharedPtr<SWindow> Window = Shown ? Shown->GetParentWindow() : nullptr;
			if (Window)
			{
				BalanceLabWindowTest::SaveShot(Window.ToSharedRef(), *this);
			}
		}, 1.5f));
	}
	if (!bWasOpen)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([WeakTab]
		{
			if (const TSharedPtr<SDockTab> Shown = WeakTab.Pin())
			{
				Shown->RequestCloseTab();
			}
		}, 0.f));
	}
	return true;
}

#endif
