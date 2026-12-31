// The ports of the item editor's hexagon: which face is clicked and what a click changes (ItemUpgrades R31).

#include "Tests/ItemBuildSlotsFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Editor.h"
#include "EditorLook/EditorHex.h"
#include "ItemEditor/ItemPortsEdit.h"
#include "Loot/LootVarietyFragment.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorHexTest, "TypicalShooter.ItemEditor.Ports.FaceUnderTheMouse", ItemBuildFixture::Flags)
bool FItemEditorHexTest::RunTest(const FString& Parameters)
{
	const FVector2D Size(UE_SQRT_3 * 100.0, 200.0);
	const FVector2D Centre = Size * 0.5;
	const auto Find = [&Size](const FVector2D& Position) { return EditorHex::FindFace(Size, Position, 0.3f); };
	const TArray<FVector2D> Corners = EditorHex::GetCorners(Size, 0.f);
	if (!TestEqual(TEXT("Six corners"), Corners.Num(), HexFaces::Num))
	{
		return false;
	}
	TestTrue(TEXT("The first one on top"), Corners[0].Equals(FVector2D(Centre.X, 0.0), 0.01));
	for (int32 Index = 0; Index < HexFaces::Num; ++Index)
	{
		const TPair<FVector2D, FVector2D> Ends = EditorHex::GetFaceCorners(Size, 0.f, HexFaces::FromIndex(Index));
		const FVector2D Middle = (Ends.Key + Ends.Value) * 0.5;
		const TOptional<EHexFace> Face = Find(FMath::Lerp(Centre, Middle, 0.8));
		TestTrue(FString::Printf(TEXT("Face %d is between its corners"), Index), Face == HexFaces::FromIndex(Index));
		TestFalse(FString::Printf(TEXT("... %d not outside"), Index), Find(FMath::Lerp(Centre, Middle, 1.1)).IsSet());
	}
	TestTrue(TEXT("The right face is on the right"), Find(FVector2D(Size.X - 5.0, Centre.Y)) == EHexFace::Right);
	TestTrue(TEXT("The bottom left one below on the left"), Find(FVector2D(Size.X * 0.25, Size.Y * 0.8)) == EHexFace::BottomLeft);
	TestFalse(TEXT("The middle is no face"), Find(Centre).IsSet());
	return true;
}

namespace ItemEditorPortsTest
{
	using namespace ItemBuildFixture;

	UItemDefinition* MakeItem()
	{
		FItem Gun(TEXT("Weapon"), { GivingPort(EHexFace::Right, TEXT("Ammo"), TEXT("Damage")) });
		UItemDefinition* Item = NewObject<UItemDefinition>(GetTransientPackage(), NAME_None, RF_Transactional);
		Item->Manifest = Manifest(Gun);
		FLootVariety_ItemFragment Variety;
		Variety.PortLayouts.AddDefaulted();
		Item->Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FLootVariety_ItemFragment>(Variety));
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemEditorPortsTest, "TypicalShooter.ItemEditor.Ports.SetAndRemoved", ItemBuildFixture::Flags)
bool FItemEditorPortsTest::RunTest(const FString& Parameters)
{
	using namespace ItemEditorPortsTest;
	UItemDefinition* Item = MakeItem();
	const auto Own = [Item] { const TArray<FItemPort>* Ports = ItemPortsEdit::Find(*Item, INDEX_NONE); return Ports ? *Ports : TArray<FItemPort>(); };
	TestEqual(TEXT("The own ports"), Own().Num(), 1);
	TestEqual(TEXT("One layout of the loot"), ItemPortsEdit::GetLayoutCount(*Item), 1);

	TestTrue(TEXT("Another role"), ItemPortsEdit::SetPort(*Item, INDEX_NONE, EHexFace::Right, Role(TEXT("Power"))));
	TestTrue(TEXT("... the rest of the port stays"), Own().Num() == 1 && Own()[0].Role == Role(TEXT("Power")) && Own()[0].Gives.Num() == 1);
	TestFalse(TEXT("The same role changes nothing"), ItemPortsEdit::SetPort(*Item, INDEX_NONE, EHexFace::Right, Role(TEXT("Power"))));

	const FGameplayTag Soul = FGameplayTag::RequestGameplayTag(TEXT("Item.Kind.Soul"));
	TestTrue(TEXT("A new port, for a resource"), ItemPortsEdit::SetPort(*Item, INDEX_NONE, EHexFace::Left, Soul));
	TestTrue(TEXT("... it takes no role"), Own().Num() == 2 && Own()[1].Face == EHexFace::Left && Own()[1].Resource == Soul && !Own()[1].Role.IsValid());
	TestTrue(TEXT("... and a role instead of the resource"), ItemPortsEdit::SetPort(*Item, INDEX_NONE, EHexFace::Left, Role(TEXT("Ammo")))
		&& Own().Num() == 2 && !Own()[1].Resource.IsValid());

	TestTrue(TEXT("Removed"), ItemPortsEdit::SetPort(*Item, INDEX_NONE, EHexFace::Right, FGameplayTag()));
	TestEqual(TEXT("... one is left"), Own().Num(), 1);
	TestFalse(TEXT("Nothing to remove"), ItemPortsEdit::SetPort(*Item, INDEX_NONE, EHexFace::Right, FGameplayTag()));

	TestTrue(TEXT("A layout has its own ports"), ItemPortsEdit::SetPort(*Item, 0, EHexFace::TopLeft, Role(TEXT("Power"))));
	const TArray<FItemPort>* Layout = ItemPortsEdit::Find(*Item, 0);
	TestTrue(TEXT("... the others stay"), Layout && Layout->Num() == 1 && Own().Num() == 1);
	TestNull(TEXT("No such layout"), ItemPortsEdit::Find(*Item, 1));

	UItemDefinition* Junk = NewObject<UItemDefinition>();
	TestNull(TEXT("Junk has no ports"), ItemPortsEdit::Find(*Junk, INDEX_NONE));
	TestFalse(TEXT("... and gets none"), ItemPortsEdit::SetPort(*Junk, INDEX_NONE, EHexFace::Right, Role(TEXT("Power"))));

	TestTrue(TEXT("Undone"), GEditor->UndoTransaction());
	TestTrue(TEXT("... the last change"), ItemPortsEdit::Find(*Item, 0) && ItemPortsEdit::Find(*Item, 0)->IsEmpty());
	return true;
}

#endif
