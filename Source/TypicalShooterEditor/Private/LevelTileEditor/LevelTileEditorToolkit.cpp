#include "LevelTileEditor/LevelTileEditorToolkit.h"

#include "IDetailsView.h"
#include "LevelTileEditor/LevelTileEditorScene.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/MultiBox/MultiBoxExtender.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "SLevelTileEditorViewport.h"
#include "SLevelTileIssueList.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Docking/SDockTab.h"

FLevelTileEditorToolkit::FLevelTileEditorToolkit() = default;

FLevelTileEditorToolkit::~FLevelTileEditorToolkit()
{
	FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
}

void FLevelTileEditorToolkit::InitEditor(const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UObject* InAsset)
{
	Asset = InAsset;
	Scene = MakeShared<FLevelTileEditorScene>();
	Viewport = SNew(SLevelTileEditorViewport, Scene.ToSharedRef());
	IssueList = SNew(SLevelTileIssueList);

	FDetailsViewArgs Args;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
	Details->SetObject(Asset);

	const TSharedRef<FExtender> ToolbarExtender = MakeShared<FExtender>();
	ToolbarExtender->AddToolBarExtension(ULevelTileEditorSettings::Get().ToolbarSection, EExtensionHook::After, GetToolkitCommands(),
		FToolBarExtensionDelegate::CreateSP(this, &FLevelTileEditorToolkit::ExtendToolbar));
	AddToolbarExtender(ToolbarExtender);
	InitAssetEditor(Mode, Host, GetToolkitFName(), MakeLayout(), true, true, Asset);

	FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FLevelTileEditorToolkit::HandleObjectPropertyChanged);
	Refresh();
}

TSharedRef<FTabManager::FLayout> FLevelTileEditorToolkit::MakeLayout() const
{
	const FLevelTileEditorWindow& Look = GetLook();
	return FTabManager::NewLayout(Look.Layout)
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(MakeStack(ELevelTileEditorTab::Viewport, Look.ViewportShare)->SetHideTabWell(true))
			->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(1.f - Look.ViewportShare)
				->Split(MakeStack(ELevelTileEditorTab::Details, 1.f - Look.IssuesShare))
				->Split(MakeStack(ELevelTileEditorTab::Issues, Look.IssuesShare))));
}

TSharedRef<FTabManager::FStack> FLevelTileEditorToolkit::MakeStack(const ELevelTileEditorTab Tab, const float Share)
{
	return FTabManager::NewStack()->SetSizeCoefficient(Share)->AddTab(LevelTileEditorWindows::GetId(Tab), ETabState::OpenedTab);
}

void FLevelTileEditorToolkit::RegisterTab(FTabManager& InTabManager, const ELevelTileEditorTab Tab, const TSharedRef<SWidget>& Content) const
{
	InTabManager.RegisterTabSpawner(LevelTileEditorWindows::GetId(Tab), FOnSpawnTab::CreateLambda([Content](const FSpawnTabArgs&) { return SNew(SDockTab)[Content]; }))
		.SetDisplayName(ULevelTileEditorSettings::Get().Tabs.FindRef(Tab)).SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FLevelTileEditorToolkit::GatherIssues(const FLevelTileEditorScene& InScene, TArray<FLevelTileIssue>& Out) const
{
	Out.Append(InScene.GetIssues());
}

int32 FLevelTileEditorToolkit::GetShownIssueCount() const
{
	return IssueList ? IssueList->GetRowCount() : 0;
}

void FLevelTileEditorToolkit::Refresh()
{
	if (!Scene || !IsValid(Asset))
	{
		return;
	}
	ShowAsset(*Scene);
	Issues.Reset();
	GatherIssues(*Scene, Issues);
	IssueList->SetIssues(Issues);
	if (!bFramed)
	{
		Viewport->Frame(Scene->GetBounds());
		bFramed = true;
	}
}

void FLevelTileEditorToolkit::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	if (IsShownObject(Object))
	{
		Refresh();
	}
}

void FLevelTileEditorToolkit::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	WorkspaceMenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(GetBaseToolkitName());
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);
	RegisterTab(*InTabManager, ELevelTileEditorTab::Viewport, Viewport.ToSharedRef());
	RegisterTab(*InTabManager, ELevelTileEditorTab::Details, Details.ToSharedRef());
	RegisterTab(*InTabManager, ELevelTileEditorTab::Issues, IssueList.ToSharedRef());
}

void FLevelTileEditorToolkit::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	for (const TPair<ELevelTileEditorTab, FText>& Tab : ULevelTileEditorSettings::Get().Tabs)
	{
		InTabManager->UnregisterTabSpawner(LevelTileEditorWindows::GetId(Tab.Key));
	}
}
