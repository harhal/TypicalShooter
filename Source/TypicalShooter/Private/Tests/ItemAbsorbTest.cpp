// An item's ability absorbs an item at its own port for a resource (ItemUpgrades R54, R54a).

#include "Tests/ItemAbilityFixture.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Items/ItemTags.h"

namespace ItemAbsorbTest
{
	using namespace ItemBuildFixture;

	FItemPort ResourcePort(const EHexFace Face, const FGameplayTag& Resource)
	{
		FItemPort Port;
		Port.Face = Face;
		Port.Resource = Resource;
		return Port;
	}

	/** Takes souls on the right and on the left, any junk at the bottom right. */
	FItem MakeEater()
	{
		FItem Eater(TEXT("Weapon"), { ResourcePort(EHexFace::Left, ItemTags::Item_Kind_Soul), ResourcePort(EHexFace::Right, ItemTags::Item_Kind_Soul),
			ResourcePort(EHexFace::BottomRight, ItemTags::Item_Kind_Junk) });
		Eater.Own(TEXT("Power"), 100.f);
		return Eater;
	}

	/** Junk of this kind, as in the game. */
	UInventoryItem* PutJunk(const FAbilityFixture& F, const FGameplayTag& Kind, const int32 Q, const int32 R, const int32 Count = 1)
	{
		FTags_ItemFragment Tags;
		Tags.Tags.AddTag(ItemTags::Item_Kind_Junk);
		Tags.Tags.AddTag(Kind);
		FStack_ItemFragment Stack;
		Stack.MaxCount = 10;
		FInventoryItemManifest Manifest = InventoryCoreTest::NamedManifest(*Kind.ToString());
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FTags_ItemFragment>(Tags));
		Manifest.Fragments.Add(TInstancedStruct<FItemFragment>::Make<FStack_ItemFragment>(Stack));
		UInventoryItem* Item = F.Inventory->AddItem(Manifest, FHhAxialCoord(Q, R));
		Item->SetItemCount(Count);
		return Item;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbsorbPortTest, "TypicalShooter.ItemAbilities.Absorb.AtItsPortsInOrder", ItemBuildFixture::Flags)
bool FItemAbsorbPortTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbsorbTest;
	FAbilityFixture F(MakeEater());
	UTestItemAbility* Ability = F.Give(F.BaseOf(F.WeaponSlot));
	UInventoryItem* Left = PutJunk(F, ItemTags::Item_Kind_Soul, -1, 0);
	UInventoryItem* Right = PutJunk(F, ItemTags::Item_Kind_Soul, 1, 0);
	UInventoryItem* Closed = PutJunk(F, ItemTags::Item_Kind_Soul, 0, -1);
	TestEqual(TEXT("A resource gives the base nothing by itself"), F.PowerOf(F.WeaponSlot), 100.f);
	TestTrue(TEXT("The right face comes first"), Ability->FindResource(ItemTags::Item_Kind_Soul) == Right);
	TestTrue(TEXT("It is absorbed"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul) == Right);
	TestFalse(TEXT("... and gone"), F.Inventory->GetItemLocation(Right).IsSet());
	TestTrue(TEXT("Then the one on the left"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul) == Left);
	TestNull(TEXT("Nothing left: refused"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul));
	TestTrue(TEXT("... a soul at a face without a port stays"), F.Inventory->GetItemLocation(Closed).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbsorbTagTest, "TypicalShooter.ItemAbilities.Absorb.ByTheTagOfThePort", ItemBuildFixture::Flags)
bool FItemAbsorbTagTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbsorbTest;
	FAbilityFixture F(MakeEater());
	UTestItemAbility* Ability = F.Give(F.BaseOf(F.WeaponSlot));
	PutJunk(F, ItemTags::Item_Kind_Chrome, 1, 0);
	TestNull(TEXT("A port for souls holds no chrome"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul));
	UInventoryItem* Bones = PutJunk(F, ItemTags::Item_Kind_Bone, 0, 1, 2);
	TestNull(TEXT("A port for junk is not asked for bones"), Ability->AbsorbItem(ItemTags::Item_Kind_Bone));
	TestNull(TEXT("No tag takes nothing"), Ability->AbsorbItem(FGameplayTag()));
	TestTrue(TEXT("A port for junk takes any junk"), Ability->AbsorbItem(ItemTags::Item_Kind_Junk) == Bones);
	TestEqual(TEXT("... one of the stack"), Bones->GetItemCount(), 1);
	TestTrue(TEXT("... then the last one"), Ability->AbsorbItem(ItemTags::Item_Kind_Junk) == Bones && !F.Inventory->GetItemLocation(Bones).IsSet());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbsorbPlacedTest, "TypicalShooter.ItemAbilities.Absorb.WhereTheItemLies", ItemBuildFixture::Flags)
bool FItemAbsorbPlacedTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbsorbTest;
	FItem Eater = MakeEater();
	Eater.Build.Ports = { ResourcePort(EHexFace::Right, ItemTags::Item_Kind_Soul) };
	FAbilityFixture F(Eater);
	UInventoryItem* Placed = F.Put(Eater, 0, 0);
	UTestItemAbility* Ability = F.Give(Placed);
	UInventoryItem* Soul = PutJunk(F, ItemTags::Item_Kind_Soul, 0, 1);
	TestNull(TEXT("Not at the port"), Ability->FindResource(ItemTags::Item_Kind_Soul));
	F.Inventory->RotateItem(Placed);
	TestTrue(TEXT("The turned item has it at the port"), Ability->FindResource(ItemTags::Item_Kind_Soul) == Soul);
	F.Inventory->RotateItem(Placed, HexFaces::Num - 1);
	F.Inventory->MoveItem(Placed, FHhAxialCoord(-1, 1)); // the soul is on its right again
	TestNull(TEXT("Out of its slot it absorbs nothing"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbsorbLinkedTest, "TypicalShooter.ItemAbilities.Absorb.ByALinkedWeapon", ItemBuildFixture::Flags)
bool FItemAbsorbLinkedTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbsorbTest;
	const FItem Host(TEXT("Weapon"), { Port(EHexFace::Right, TEXT("Weapon")) });
	FItem Eater = MakeEater();
	Eater.Build.Ability = UTestItemAbility::StaticClass();
	FAbilityFixture F(Host);
	const UInventoryItem* Linked = F.Put(Eater, 1, 0);
	F.Give(F.BaseOf(F.WeaponSlot));
	UInventoryItem* Soul = PutJunk(F, ItemTags::Item_Kind_Soul, 2, 0);
	const FGameplayAbilitySpec* Spec = F.Asc->GetActivatableAbilities().FindByPredicate([Linked](const FGameplayAbilitySpec& Each) { return Each.SourceObject == Linked; });
	UTestItemAbility* Ability = Spec ? Cast<UTestItemAbility>(Spec->GetPrimaryInstance()) : nullptr;
	if (!TestNotNull(TEXT("The linked weapon has its ability"), Ability))
	{
		return false;
	}
	TestTrue(TEXT("It absorbs at its own port"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul) == Soul);
	TestEqual(TEXT("... and is told of it itself"), Ability->Triggers.Num(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FItemAbsorbServerTest, "TypicalShooter.ItemAbilities.Absorb.OnlyByTheServer", ItemBuildFixture::Flags)
bool FItemAbsorbServerTest::RunTest(const FString& Parameters)
{
	using namespace ItemAbsorbTest;
	FAbilityFixture F(MakeEater());
	UTestItemAbility* Ability = F.Give(F.BaseOf(F.WeaponSlot));
	UInventoryItem* Soul = PutJunk(F, ItemTags::Item_Kind_Soul, 1, 0);
	F.Actor->SetRole(ROLE_SimulatedProxy);
	TestTrue(TEXT("A client sees the resource"), Ability->FindResource(ItemTags::Item_Kind_Soul) == Soul);
	TestNull(TEXT("... and absorbs nothing"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul));
	F.Actor->SetRole(ROLE_Authority);
	F.Inventory->SetLocked(true);
	TestNull(TEXT("Nothing out of a locked inventory"), Ability->AbsorbItem(ItemTags::Item_Kind_Soul));
	F.Inventory->SetLocked(false);
	TestTrue(TEXT("Refusals tell nothing"), Ability->Triggers.IsEmpty());

	Ability->AbsorbItem(ItemTags::Item_Kind_Soul);
	if (TestEqual(TEXT("An absorbed item is a trigger"), Ability->Triggers.Num(), 1))
	{
		TestEqual(TEXT("... of its kind"), Ability->Triggers[0].Kind, ItemTriggerTags::Item_Trigger_Absorbed.GetTag());
		TestEqual(TEXT("... of one unit"), Ability->Triggers[0].Amount, 1.f);
	}
	return true;
}

#endif
