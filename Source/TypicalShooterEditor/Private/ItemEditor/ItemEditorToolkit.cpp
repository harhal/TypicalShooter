#include "ItemEditor/ItemEditorToolkit.h"

#include "IDetailsView.h"
#include "ItemEditor/ItemBench.h"
#include "ItemEditor/SItemBenchPanel.h"
#include "ItemEditor/SItemPortsPanel.h"
#include "Items/ItemDefinition.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "SItemProblemList.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Docking/SDockTab.h"

namespace ItemEditorToolkitPrivate
{
	/** Id of a tab: the name of its enum value. */
	FName GetId(const EItemEditorTab Tab)
	{
		return FName(StaticEnum<EItemEditorTab>()->GetNameStringByValue(static_cast<int64>(Tab)));
	}

	TSharedRef<FTabManager::FStack> MakeStack(const EItemEditorTab Tab, const float Share)
	{
		return FTabManager::NewStack()->SetSizeCoefficient(Share)->AddTab(GetId(Tab), ETabState::OpenedTab);
	}
}

FItemEditorToolkit::~FItemEditorToolkit()
{
	FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
}

void FItemEditorToolkit::InitEditor(const EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UItemDefinition* InItem)
{
	Item = InItem;
	Ports = SNew(SItemPortsPanel, InItem);
	Bench = SNew(SItemBenchPanel, InItem);
	Problems = SNew(SItemProblemList);

	FDetailsViewArgs Args;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	Details = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
	Details->SetObject(InItem);

	InitAssetEditor(Mode, Host, GetToolkitFName(), MakeLayout(), true, true, InItem);
	FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &FItemEditorToolkit::HandleObjectPropertyChanged);
	Refresh();
}

int32 FItemEditorToolkit::GetShownProblemCount() const
{
	return Problems ? Problems->GetRowCount() : 0;
}

TSharedRef<FTabManager::FLayout> FItemEditorToolkit::MakeLayout()
{
	using namespace ItemEditorToolkitPrivate;
	const UItemEditorSettings& Look = UItemEditorSettings::Get();
	return FTabManager::NewLayout(Look.Layout)
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(Look.PortsShare)
				->Split(MakeStack(EItemEditorTab::Ports, 1.f - Look.ProblemsShare))
				->Split(MakeStack(EItemEditorTab::Problems, Look.ProblemsShare)))
			->Split(MakeStack(EItemEditorTab::Details, 1.f - Look.PortsShare - Look.BenchShare))
			->Split(MakeStack(EItemEditorTab::Bench, Look.BenchShare)));
}

void FItemEditorToolkit::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	WorkspaceMenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(GetBaseToolkitName());
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);
	const TPair<EItemEditorTab, TSharedRef<SWidget>> Tabs[] = {
		{ EItemEditorTab::Ports, Ports.ToSharedRef() }, { EItemEditorTab::Problems, Problems.ToSharedRef() }, { EItemEditorTab::Details, Details.ToSharedRef() },
		{ EItemEditorTab::Bench, Bench.ToSharedRef() } };
	for (const TPair<EItemEditorTab, TSharedRef<SWidget>>& Tab : Tabs)
	{
		InTabManager->RegisterTabSpawner(ItemEditorToolkitPrivate::GetId(Tab.Key),
			FOnSpawnTab::CreateLambda([Content = Tab.Value](const FSpawnTabArgs&) { return SNew(SDockTab)[Content]; }))
			.SetDisplayName(UItemEditorSettings::Get().Tabs.FindRef(Tab.Key)).SetGroup(WorkspaceMenuCategory.ToSharedRef());
	}
}

void FItemEditorToolkit::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	for (const TPair<EItemEditorTab, FText>& Tab : UItemEditorSettings::Get().Tabs)
	{
		InTabManager->UnregisterTabSpawner(ItemEditorToolkitPrivate::GetId(Tab.Key));
	}
}

void FItemEditorToolkit::HandleObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	if (Object == Item)
	{
		Refresh();
	}
}

void FItemEditorToolkit::Refresh()
{
	if (Item.IsValid() && Problems)
	{
		Problems->SetProblems(Item->FindProblems());
		Bench->GetBench().Refresh();
	}
}
