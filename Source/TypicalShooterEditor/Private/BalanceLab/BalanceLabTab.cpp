#include "BalanceLab/BalanceLabTab.h"

#include "BalanceLab/SBalanceLabWindow.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/IConsoleManager.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "BalanceLab"

namespace BalanceLabTabPrivate
{
	const FName TabName = TEXT("BalanceLab");

	TSharedRef<SDockTab> Spawn(const FSpawnTabArgs& Args)
	{
		return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SBalanceLabWindow)];
	}

	void AddToMenu()
	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
		FToolMenuSection& Section = Menu->FindOrAddSection("TypicalShooter", LOCTEXT("MenuSection", "Typical Shooter"));
		Section.AddMenuEntry(TabName, LOCTEXT("MenuEntry", "Balance Lab"), LOCTEXT("MenuEntryTip", "How far a setup gets in a fight, and what it depends on"),
			FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&BalanceLabTab::Open)));
	}

	FAutoConsoleCommand OpenCommand(TEXT("TypicalShooter.BalanceLab"), TEXT("Opens the balance lab"), FConsoleCommandDelegate::CreateStatic(&BalanceLabTab::Open));
}

void BalanceLabTab::Register()
{
	using namespace BalanceLabTabPrivate;
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(TabName, FOnSpawnTab::CreateStatic(&Spawn))
		.SetDisplayName(LOCTEXT("TabTitle", "Balance Lab"))
		.SetMenuType(ETabSpawnerMenuType::Hidden); // opened from the Tools menu entry
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&AddToMenu));
}

void BalanceLabTab::Unregister()
{
	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(BalanceLabTabPrivate::TabName);
	}
}

void BalanceLabTab::Open()
{
	if (!FGlobalTabmanager::Get()->HasTabSpawner(BalanceLabTabPrivate::TabName))
	{
		Register(); // compiled into a running editor
	}
	FGlobalTabmanager::Get()->TryInvokeTab(BalanceLabTabPrivate::TabName);
}

#undef LOCTEXT_NAMESPACE
