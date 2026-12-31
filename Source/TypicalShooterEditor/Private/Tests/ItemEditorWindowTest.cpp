// The window of an item asset (ItemUpgrades R31, R33); in a rendering editor saves Saved/Screenshots/WindowsEditor/ItemEditor.png.

#include "Tests/ItemBuildTestFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "ItemEditor/ItemBench.h"
#include "ItemEditor/ItemEditorToolkit.h"
#include "ItemEditor/ItemPortsEdit.h"
#include "ItemEditor/SItemBenchPanel.h"
#include "ItemEditor/SItemPortsPanel.h"
#include "Items/ItemDefinition.h"
#include "Loot/LootItemTemplate.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tests/EditorWindowShot.h"
#include "Tests/ItemExampleContent.h"
#include "UObject/Package.h"

namespace ItemEditorWindowTest
{
	UAssetEditorSubsystem& Editors() { return *GEditor->GetEditorSubsystem<UAssetEditorSubsystem>(); }

	FItemEditorToolkit* Open(UObject* Asset)
	{
		Editors().OpenEditorForAsset(Asset);
		IAssetEditorInstance* Instance = Editors().FindEditorForAsset(Asset, false);
		return Instance && Instance->GetEditorName() == UItemEditorSettings::Get().Toolkit ? static_cast<FItemEditorToolkit*>(Instance) : nullptr;
	}

	/** A copy of a game item nobody saves. */
	template <typename T>
	T* MakeAsset(const TCHAR* Name, const UItemDefinition* Source)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/ItemEditorTest/%s"), Name));
		T* Item = NewObject<T>(Package, Name, RF_Public | RF_Standalone | RF_Transactional);
		if (Source)
		{
			Item->Manifest = Source->Manifest;
		}
		return Item;
	}

	void Discard(UObject* Asset)
	{
		Editors().CloseAllEditorsForAsset(Asset);
		Asset->ClearFlags(RF_Public | RF_Standalone);
		Asset->MarkAsGarbage();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorWindowTest, "TypicalShooter.ItemEditor.Window.ShowsTheItem", ItemBuildFixture::Flags)
bool FItemEditorWindowTest::RunTest(const FString& Parameters)
{
	using namespace ItemEditorWindowTest;
	using namespace ItemBuildFixture;
	UItemDefinition* Item = MakeAsset<UItemDefinition>(TEXT("DA_Item_Test"), ItemExampleContent::Load(TEXT("Gauss")));
	FItemEditorToolkit* Editor = Open(Item);
	if (!TestNotNull(TEXT("An item opens in the item editor"), Editor))
	{
		Discard(Item);
		return false;
	}
	TestEqual(TEXT("A good item: no problems"), Editor->GetShownProblemCount(), 0);
	TestEqual(TEXT("The own ports are shown first"), Editor->GetPortsPanel()->GetLayout(), static_cast<int32>(INDEX_NONE));

	Editor->GetPortsPanel()->SetLayout(0);
	TestTrue(TEXT("A port of the shown layout changes"), Editor->GetPortsPanel()->SetPort(EHexFace::Right, Role(TEXT("Power"))));
	const TArray<FItemPort>* Ports = ItemPortsEdit::Find(*Item, 0);
	TestTrue(TEXT("... in the asset"), Ports && Ports->ContainsByPredicate([](const FItemPort& Port) { return Port.Face == EHexFace::Right && Port.Role == Role(TEXT("Power")); }));

	const UItemBench& Bench = Editor->GetBenchPanel()->GetBench();
	TestTrue(TEXT("The bench counts the item"), Bench.GetNodes().Num() == 1 && Bench.GetItem(0).Definition == Item);
	int32 Counts = 0;
	Editor->GetBenchPanel()->GetBench().OnCounted.AddLambda([&Counts] { ++Counts; });
	ItemPortsEdit::SetPort(*Item, INDEX_NONE, EHexFace::Right, FGameplayTag());
	TestTrue(TEXT("... anew after a change"), Counts > 0);

	Item->Manifest.Fragments[0].Reset();
	Item->PostEditChange();
	TestTrue(TEXT("A mistake is shown at once"), Editor->GetShownProblemCount() > 0);
	Discard(Item);

	ULootItemTemplate* Old = MakeAsset<ULootItemTemplate>(TEXT("DA_Loot_Test"), nullptr);
	TestNull(TEXT("A template of the old power grid keeps the plain window"), Open(Old));
	Discard(Old);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorScreenshotTest, "TypicalShooter.ItemEditor.Window.Screenshot", ItemBuildFixture::Flags)
bool FItemEditorScreenshotTest::RunTest(const FString& Parameters)
{
	using namespace ItemEditorWindowTest;
	UItemDefinition* Item = MakeAsset<UItemDefinition>(TEXT("DA_Item_Shot"), ItemExampleContent::Load(TEXT("Gauss")));
	FItemEditorToolkit* Editor = Open(Item);
	if (!TestNotNull(TEXT("The gauss opens"), Editor) || !FApp::CanEverRender())
	{
		Discard(Item);
		return true;
	}
	const auto Put = [Editor](const int32 Q, const int32 R, const TCHAR* Name) { Editor->GetBenchPanel()->GetBench().Put(FHhAxialCoord(Q, R), *ItemExampleContent::Load(Name)); };
	Put(1, 0, TEXT("Rockets"));
	Put(0, -1, TEXT("PowerCell"));
	Put(-1, 1, TEXT("Radiator"));
	Put(-2, 0, TEXT("Radiator"));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([Editor] { Editor->BringToolkitToFront(); }, 0.f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([this, Editor] { EditorWindowShot::Save(*Editor, TEXT("ItemEditor"), *this); }, 1.5f));
	ADD_LATENT_AUTOMATION_COMMAND(FDelayedFunctionLatentCommand([Item] { Discard(Item); }, 0.f));
	return true;
}

#endif
