#include "BalanceLab/BalanceLabTab.h"

#include "BalanceLab/BalanceLabLookSettings.h"
#include "BalanceLab/SBalanceLabWindow.h"
#include "Framework/Docking/TabManager.h"
#include "HAL/IConsoleManager.h"
#include "ToolMenus.h"
#include "Widgets/Docking/SDockTab.h"

namespace BalanceLabTabPrivate
{
	TSharedRef<SDockTab> Spawn(const FSpawnTabArgs& Args)
	{
		return SNew(SDockTab).TabRole(ETabRole::NomadTab)[SNew(SBalanceLabWindow)];
	}

	void AddToMenu()
	{
		const UBalanceLabLookSettings& Look = UBalanceLabLookSettings::Get();
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(Look.Menu);
		FToolMenuSection& Section = Menu->FindOrAddSection(Look.MenuSection, BalanceText::Get(EBalanceText::MenuSection));
		Section.AddMenuEntry(Look.TabName, BalanceText::Get(EBalanceText::MenuEntry), BalanceText::Get(EBalanceText::MenuEntryTip),
			FSlateIcon(), FUIAction(FExecuteAction::CreateStatic(&BalanceLabTab::Open)));
	}

	FAutoConsoleCommand OpenCommand(TEXT("TypicalShooter.BalanceLab"), TEXT("Opens the balance lab"), FConsoleCommandDelegate::CreateStatic(&BalanceLabTab::Open));
}

void BalanceLabTab::Register()
{
	using namespace BalanceLabTabPrivate;
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(UBalanceLabLookSettings::Get().TabName, FOnSpawnTab::CreateStatic(&Spawn))
		.SetDisplayName(BalanceText::Get(EBalanceText::TabTitle))
		.SetMenuType(ETabSpawnerMenuType::Hidden); // opened from the Tools menu entry
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateStatic(&AddToMenu));
}

void BalanceLabTab::Unregister()
{
	if (FSlateApplication::IsInitialized())
	{
		FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(UBalanceLabLookSettings::Get().TabName);
	}
}

void BalanceLabTab::Open()
{
	if (!FGlobalTabmanager::Get()->HasTabSpawner(UBalanceLabLookSettings::Get().TabName))
	{
		Register(); // compiled into a running editor
	}
	FGlobalTabmanager::Get()->TryInvokeTab(UBalanceLabLookSettings::Get().TabName);
}
