// Trigger slots of a tile prefab read from its class match the spawned prefab (PuzzleSlots R1, R2).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/Tiles/LevelTriggerSlotComponent.h"
#include "LevelGen/Tiles/LevelTriggerSlots.h"
#include "ShootingTestFixture.h"
#include "UObject/Package.h"

namespace PuzzleSlotsCollectTest
{
	UBlueprint* MakeBlueprint(UClass* Parent, const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/PuzzleSlotsCollectTest/%s"), Name));
		return FKismetEditorUtilities::CreateBlueprint(Parent, Package, Name, BPTYPE_Normal, UBlueprint::StaticClass(),
			UBlueprintGeneratedClass::StaticClass());
	}

	USCS_Node* AddNode(UBlueprint& Blueprint, UClass* Class, const FName Name, const FTransform& Relative)
	{
		USCS_Node* Node = Blueprint.SimpleConstructionScript->CreateNode(Class, Name);
		CastChecked<USceneComponent>(Node->ComponentTemplate)->SetRelativeTransform(Relative);
		return Node;
	}

	USCS_Node* AddSlot(UBlueprint& Blueprint, const FName Name, const FTransform& Relative, const int32 Kinds)
	{
		USCS_Node* Node = AddNode(Blueprint, ULevelTriggerSlotComponent::StaticClass(), Name, Relative);
		CastChecked<ULevelTriggerSlotComponent>(Node->ComponentTemplate)->Kinds = Kinds;
		return Node;
	}

	void Release(UBlueprint* Blueprint)
	{
		Blueprint->ClearFlags(RF_Public | RF_Standalone);
		Blueprint->MarkAsGarbage();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPuzzleSlotsCollectTest, "TypicalShooter.PuzzleSlots.Collect", ShootingTest::Flags)
bool FPuzzleSlotsCollectTest::RunTest(const FString& Parameters)
{
	using namespace PuzzleSlotsCollectTest;
	const int32 TargetButton = ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Target, EArenaTriggerKind::Button});
	const int32 Destructible = ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Destructible});
	const int32 Button = ULevelTriggerSlotComponent::MakeKinds({EArenaTriggerKind::Button});

	// Base: root > body (moved, turned) > slot; a slot on the root.
	UBlueprint* Base = MakeBlueprint(AActor::StaticClass(), TEXT("BP_SlotBase"));
	USCS_Node* Root = AddNode(*Base, USceneComponent::StaticClass(), TEXT("Root"), FTransform::Identity);
	Base->SimpleConstructionScript->AddNode(Root);
	USCS_Node* Body = AddNode(*Base, USceneComponent::StaticClass(), TEXT("Body"), FTransform(FRotator(0.0, 90.0, 0.0), FVector(100.0, 0.0, 50.0)));
	Root->AddChildNode(Body);
	Body->AddChildNode(AddSlot(*Base, TEXT("SlotOnBody"), FTransform(FRotator(10.0, 0.0, 0.0), FVector(10.0, 0.0, 0.0)), TargetButton));
	Root->AddChildNode(AddSlot(*Base, TEXT("SlotOnRoot"), FTransform(FVector(0.0, 0.0, 200.0)), Destructible));
	FKismetEditorUtilities::CompileBlueprint(Base);

	// Derived: a slot under the inherited body.
	UBlueprint* Derived = MakeBlueprint(Base->GeneratedClass, TEXT("BP_SlotDerived"));
	USCS_Node* Inherited = AddSlot(*Derived, TEXT("SlotOnInherited"), FTransform(FVector(0.0, 30.0, 0.0)), Button);
	Inherited->SetParent(Body);
	Derived->SimpleConstructionScript->AddNode(Inherited);
	FKismetEditorUtilities::CompileBlueprint(Derived);

	const TArray<FLevelTileTriggerSlot> Slots = LevelTriggerSlots::Collect(Derived->GeneratedClass);
	TestEqual(TEXT("All three slots"), Slots.Num(), 3);
	TestTrue(TEXT("A plain actor class has none"), LevelTriggerSlots::Collect(AActor::StaticClass()).IsEmpty());

	ShootingTest::FWorldFixture Fixture;
	const AActor* Spawned = Fixture.World->SpawnActor<AActor>(Derived->GeneratedClass, FTransform::Identity);
	TArray<ULevelTriggerSlotComponent*> Components;
	Spawned->GetComponents(Components);
	TestEqual(TEXT("The spawned prefab has three slots"), Components.Num(), 3);
	for (const ULevelTriggerSlotComponent* Component : Components)
	{
		const FLevelTileTriggerSlot* Read = Slots.FindByPredicate([Component](const FLevelTileTriggerSlot& Slot) { return Slot.Kinds == Component->Kinds; });
		if (TestNotNull(*FString::Printf(TEXT("Slot %s is read"), *Component->GetName()), Read))
		{
			TestTrue(*FString::Printf(TEXT("%s: same place"), *Component->GetName()),
				Read->Transform.GetLocation().Equals(Component->GetComponentLocation(), 0.01));
			TestTrue(*FString::Printf(TEXT("%s: same facing"), *Component->GetName()),
				Read->Transform.GetRotation().Equals(Component->GetComponentQuat(), 1e-4));
		}
	}
	Release(Derived);
	Release(Base);
	return true;
}

#endif
