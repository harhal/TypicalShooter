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

#define LOCTEXT_NAMESPACE "LevelTileEditor"

const FName FLevelTileEditorToolkit::ViewportTabId(TEXT("LevelTileEditor_Viewport"));
const FName FLevelTileEditorToolkit::DetailsTabId(TEXT("LevelTileEditor_Details"));
const FName FLevelTileEditorToolkit::IssuesTabId(TEXT("LevelTileEditor_Issues"));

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
	ToolbarExtender->AddToolBarExtension("Asset", EExtensionHook::After, GetToolkitCommands(),
		FToolBarExtensionDelegate::CreateSP(this, &FLevelTileEditorToolkit::ExtendToolbar));
	AddToolbarExtender(ToolbarExtender);
	InitAssetEditor(Mode, Host, GetToolkitFName(), MakeLayout(), true, true, Asset);

	FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FLevelTileEditorToolkit::HandleObjectPropertyChanged);
	Refresh();
}

TSharedRef<FTabManager::FLayout> FLevelTileEditorToolkit::MakeLayout() const
{
	return FTabManager::NewLayout(GetLayoutName())
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(FTabManager::NewStack()->SetSizeCoefficient(0.65f)->AddTab(ViewportTabId, ETabState::OpenedTab)->SetHideTabWell(true))
			->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(0.35f)
				->Split(FTabManager::NewStack()->SetSizeCoefficient(0.7f)->AddTab(DetailsTabId, ETabState::OpenedTab))
				->Split(FTabManager::NewStack()->SetSizeCoefficient(0.3f)->AddTab(IssuesTabId, ETabState::OpenedTab))));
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
	auto Spawner = [](TSharedPtr<SWidget> Content)
	{
		return FOnSpawnTab::CreateLambda([Content](const FSpawnTabArgs&) { return SNew(SDockTab)[Content.ToSharedRef()]; });
	};
	InTabManager->RegisterTabSpawner(ViewportTabId, Spawner(Viewport))
		.SetDisplayName(LOCTEXT("Viewport", "Viewport")).SetGroup(WorkspaceMenuCategory.ToSharedRef());
	InTabManager->RegisterTabSpawner(DetailsTabId, Spawner(Details))
		.SetDisplayName(LOCTEXT("Details", "Details")).SetGroup(WorkspaceMenuCategory.ToSharedRef());
	InTabManager->RegisterTabSpawner(IssuesTabId, Spawner(IssueList))
		.SetDisplayName(LOCTEXT("Issues", "Issues")).SetGroup(WorkspaceMenuCategory.ToSharedRef());
}

void FLevelTileEditorToolkit::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(ViewportTabId);
	InTabManager->UnregisterTabSpawner(DetailsTabId);
	InTabManager->UnregisterTabSpawner(IssuesTabId);
}

#undef LOCTEXT_NAMESPACE
