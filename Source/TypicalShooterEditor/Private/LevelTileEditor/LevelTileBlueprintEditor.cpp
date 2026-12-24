#include "LevelTileEditor/LevelTileBlueprintEditor.h"

#include "BlueprintEditor.h"
#include "BlueprintEditorModes.h"
#include "BlueprintEditorModule.h"
#include "BlueprintEditorTabs.h"
#include "LevelGen/Tiles/LevelCellsTileActor.h"
#include "LevelTileEditor/LevelTileBlueprintPreview.h"
#include "LevelTileEditor/LevelTileEditorSettings.h"
#include "LevelTileEditor/SLevelCoreCellsPanel.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"
#include "SLevelTileBlueprintIssues.h"
#include "Widgets/Docking/SDockTab.h"
#include "WorkflowOrientedApp/WorkflowTabFactory.h"
#include "WorkflowOrientedApp/WorkflowTabManager.h"

namespace LevelTileBlueprintEditorPrivate
{
	/** A tab of the window; its factory lives as long as the window and holds the preview. */
	class FTabSummoner : public FWorkflowTabFactory
	{
	public:
		using FMakeBody = TFunction<TSharedRef<SWidget>(const TSharedRef<FLevelTileBlueprintPreview>&)>;

		FTabSummoner(const ELevelTileEditorTab Tab, const TSharedRef<FBlueprintEditor>& Editor, const TSharedRef<FLevelTileBlueprintPreview>& InPreview, FMakeBody InMakeBody)
			: FWorkflowTabFactory(LevelTileEditorWindows::GetId(Tab), Editor)
			, Preview(InPreview)
			, MakeBody(MoveTemp(InMakeBody))
		{
			TabLabel = ViewMenuDescription = ULevelTileEditorSettings::Get().Tabs.FindRef(Tab);
			bIsSingleton = true;
		}

		virtual TSharedRef<SWidget> CreateTabBody(const FWorkflowTabSpawnInfo& Info) const override { return MakeBody(Preview); }

	private:
		TSharedRef<FLevelTileBlueprintPreview> Preview;
		FMakeBody MakeBody;
	};

	TArray<TWeakPtr<FLevelTileBlueprintPreview>> Previews;
	FDelegateHandle EngineHandle;
	FDelegateHandle TabsHandle;

	TSharedRef<SWidget> MakeIssues(const TSharedRef<FLevelTileBlueprintPreview>& Preview)
	{
		return SNew(SLevelTileBlueprintIssues, Preview);
	}

	TSharedRef<SWidget> MakeCells(const TSharedRef<FLevelTileBlueprintPreview>& Preview)
	{
		// A compile makes a new default object: ask for it every time.
		const TSharedRef<SLevelCoreCellsPanel> Panel = SNew(SLevelCoreCellsPanel)
			.Core_Lambda([Weak = Preview.ToWeakPtr()]
			{
				const TSharedPtr<FLevelTileBlueprintPreview> Shown = Weak.Pin();
				return Shown ? Cast<ALevelCellsTileActor>(Shown->GetTile()) : nullptr;
			});
		Preview->OnRefreshed().AddSP(Panel, &SLevelCoreCellsPanel::RecountSlots);
		return Panel;
	}

	/**
	 * Opens Tab beside the live tab Neighbor. The saved layouts of blueprint windows know nothing of it and would open it in
	 * a window of its own: a blank tab of its name holds the place while it opens.
	 */
	void OpenBeside(FTabManager& Tabs, const ELevelTileEditorTab Tab, const FName Neighbor)
	{
		const FName Id = LevelTileEditorWindows::GetId(Tab);
		if (!Tabs.HasTabSpawner(Id) || Tabs.FindExistingLiveTab(FTabId(Id)) || !Tabs.FindExistingLiveTab(FTabId(Neighbor)))
		{
			return;
		}
		const TSharedRef<SDockTab> Place = SNew(SDockTab);
		Tabs.InsertNewDocumentTab(Id, FTabManager::FLiveTabSearch(Neighbor), Place);
		Tabs.TryInvokeTab(FTabId(Id));
		Place->RequestCloseTab();
	}

	/** Shows the tile's tabs: the issues at the bottom or by the details, the cells behind the details. */
	void OpenTabs(const TWeakPtr<FBlueprintEditor>& Editor)
	{
		const TSharedPtr<FBlueprintEditor> Window = Editor.Pin();
		const TSharedPtr<FTabManager> Tabs = Window ? Window->GetTabManager() : nullptr;
		if (Tabs)
		{
			const bool bBottom = Tabs->FindExistingLiveTab(FTabId(FBlueprintEditorTabs::CompilerResultsID)).IsValid();
			OpenBeside(*Tabs, ELevelTileEditorTab::Issues, bBottom ? FBlueprintEditorTabs::CompilerResultsID : FBlueprintEditorTabs::DetailsID);
			OpenBeside(*Tabs, ELevelTileEditorTab::Cells, FBlueprintEditorTabs::DetailsID);
			Tabs->TryInvokeTab(FBlueprintEditorTabs::DetailsID);
		}
	}

	void RegisterTabs(FWorkflowAllowedTabSet& Tabs, const FName Mode, const TSharedPtr<FBlueprintEditor> Editor)
	{
		const UBlueprint* Blueprint = Editor ? Editor->GetBlueprintObj() : nullptr;
		const UClass* Class = Blueprint ? Blueprint->GeneratedClass.Get() : nullptr;
		if (Mode != FBlueprintEditorApplicationModes::StandardBlueprintEditorMode || !Class || !Class->IsChildOf<ALevelTileActor>())
		{
			return;
		}
		const TSharedRef<FLevelTileBlueprintPreview> Preview = FLevelTileBlueprintPreview::Create(Editor.ToSharedRef());
		Previews.RemoveAll([](const TWeakPtr<FLevelTileBlueprintPreview>& Each) { return !Each.IsValid(); });
		Previews.Add(Preview);
		Tabs.RegisterFactory(MakeShared<FTabSummoner>(ELevelTileEditorTab::Issues, Editor.ToSharedRef(), Preview, &MakeIssues));
		if (Class->IsChildOf<ALevelCellsTileActor>())
		{
			Tabs.RegisterFactory(MakeShared<FTabSummoner>(ELevelTileEditorTab::Cells, Editor.ToSharedRef(), Preview, &MakeCells));
		}
		// The window is still being made.
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak = Editor.ToWeakPtr()](float)
		{
			OpenTabs(Weak);
			return false;
		}));
	}

	void Hook()
	{
		FBlueprintEditorModule& Module = FModuleManager::LoadModuleChecked<FBlueprintEditorModule>("Kismet");
		TabsHandle = Module.OnRegisterTabsForEditor().AddStatic(&RegisterTabs);
	}
}

void LevelTileBlueprintEditor::Register()
{
	using namespace LevelTileBlueprintEditorPrivate;
	// The blueprint editor's module needs the editor, which is made after this one's startup.
	EngineHandle = FCoreDelegates::GetOnPostEngineInit().AddStatic(&Hook);
}

void LevelTileBlueprintEditor::Unregister()
{
	using namespace LevelTileBlueprintEditorPrivate;
	FCoreDelegates::GetOnPostEngineInit().Remove(EngineHandle);
	if (FBlueprintEditorModule* Module = FModuleManager::GetModulePtr<FBlueprintEditorModule>("Kismet"))
	{
		Module->OnRegisterTabsForEditor().Remove(TabsHandle);
	}
}

TSharedPtr<FLevelTileBlueprintPreview> LevelTileBlueprintEditor::FindPreview(const UBlueprint& Blueprint)
{
	for (const TWeakPtr<FLevelTileBlueprintPreview>& Each : LevelTileBlueprintEditorPrivate::Previews)
	{
		const TSharedPtr<FLevelTileBlueprintPreview> Preview = Each.Pin();
		if (Preview && Preview->GetBlueprint() == &Blueprint)
		{
			return Preview;
		}
	}
	return nullptr;
}
