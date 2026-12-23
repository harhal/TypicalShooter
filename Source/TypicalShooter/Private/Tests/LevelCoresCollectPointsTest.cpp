// Reward and spawn points of a tile prefab read from its class (LevelGenerationRules B4).

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "ItemsContainer.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "LevelGen/Tiles/LevelTilePointComponents.h"
#include "LevelGen/Tiles/LevelTilePoints.h"
#include "LevelGen/Tiles/LevelSlotComponent.h"
#include "UObject/Package.h"

namespace LevelCoresCollectPointsTest
{
	USCS_Node* AddNode(UBlueprint& Blueprint, UClass* Class, const FName Name, const FTransform& Relative)
	{
		USCS_Node* Node = Blueprint.SimpleConstructionScript->CreateNode(Class, Name);
		CastChecked<USceneComponent>(Node->ComponentTemplate)->SetRelativeTransform(Relative);
		return Node;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLevelCoresCollectPointsTest, "TypicalShooter.LevelCores.CollectPoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FLevelCoresCollectPointsTest::RunTest(const FString& Parameters)
{
	using namespace LevelCoresCollectPointsTest;
	UPackage* Package = CreatePackage(TEXT("/Temp/LevelCoresCollectPointsTest/BP_PointsTile"));
	UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), Package, TEXT("BP_PointsTile"),
		BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass());

	// Root > podium (raised) > reward point; two spawn points on the root; a trigger slot that is no point.
	USCS_Node* Root = AddNode(*Blueprint, USceneComponent::StaticClass(), TEXT("Root"), FTransform::Identity);
	Blueprint->SimpleConstructionScript->AddNode(Root);
	USCS_Node* Podium = AddNode(*Blueprint, USceneComponent::StaticClass(), TEXT("Podium"), FTransform(FVector(100.0, 0.0, 40.0)));
	Root->AddChildNode(Podium);
	USCS_Node* Reward = AddNode(*Blueprint, ULevelRewardPointComponent::StaticClass(), TEXT("Reward"), FTransform(FVector(0.0, 0.0, 10.0)));
	CastChecked<ULevelRewardPointComponent>(Reward->ComponentTemplate)->ContainerClass = AItemsContainer::StaticClass();
	Podium->AddChildNode(Reward);
	Root->AddChildNode(AddNode(*Blueprint, ULevelSpawnPointComponent::StaticClass(), TEXT("HatchA"), FTransform(FVector(-200.0, 0.0, 0.0))));
	Root->AddChildNode(AddNode(*Blueprint, ULevelSpawnPointComponent::StaticClass(), TEXT("HatchB"), FTransform(FVector(0.0, 200.0, 0.0))));
	Root->AddChildNode(AddNode(*Blueprint, ULevelSlotComponent::StaticClass(), TEXT("Slot"), FTransform::Identity));
	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	const FLevelTilePoints Points = LevelTilePoints::Collect(Blueprint->GeneratedClass);
	TestEqual(TEXT("One reward point"), Points.Rewards.Num(), 1);
	TestEqual(TEXT("Two spawn points"), Points.Spawns.Num(), 2);
	if (Points.Rewards.Num() == 1)
	{
		TestTrue(TEXT("Reward point on top of the podium"), Points.Rewards[0].GetLocation().Equals(FVector(100.0, 0.0, 50.0)));
	}
	if (Points.Spawns.Num() == 2)
	{
		TestTrue(TEXT("Spawn points where placed"), Points.Spawns[0].GetLocation().Equals(FVector(-200.0, 0.0, 0.0))
			&& Points.Spawns[1].GetLocation().Equals(FVector(0.0, 200.0, 0.0)));
	}
	TestTrue(TEXT("A plain actor class has no points"), LevelTilePoints::Collect(AActor::StaticClass()).IsEmpty());

	Blueprint->ClearFlags(RF_Public | RF_Standalone);
	Blueprint->MarkAsGarbage();
	return true;
}

#endif
