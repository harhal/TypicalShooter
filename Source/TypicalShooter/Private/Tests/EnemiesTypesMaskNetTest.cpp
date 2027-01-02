// The demons' masks over the network (Docs/Features/DemonMasks.md R6), Play In Editor on Lvl_TestSandbox as a listen server with a
// client: who gets a demon in the middle of its attack sees the mask distorted without a snap, and then its end.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Enemies/EnemyCharacter.h"
#include "Enemies/Types/EnemyTelegraphComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Tests/DemonMaskLook.h"
#include "Tests/EnemyTypesTestContent.h"
#include "Tests/NeoPlasmaNetScene.h"

namespace EnemiesTypesMaskNetTest
{
	using FNetScene = NeoPlasmaNetTest::FNetScene;

	struct FStage
	{
		TWeakObjectPtr<AEnemyCharacter> Demon;

		/** In the air near the client's player, without its AI; the clients do not get it yet. */
		void Spawn()
		{
			UClass* Class = EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Buffer);
			const APlayerController* Player = FNetScene::Clients()[0]->GetFirstPlayerController();
			const FTransform Place(Player->GetPawn()->GetActorLocation() + FVector(300.0, 0.0, 50.0));
			AEnemyCharacter* New = FNetScene::Server()->SpawnActorDeferred<AEnemyCharacter>(Class, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			New->AutoPossessAI = EAutoPossessAI::Disabled;
			New->SetReplicates(false);
			New->FinishSpawning(Place);
			New->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
			Demon = New;
		}

		UEnemyTelegraphComponent& Sign() const { return *Demon->FindComponentByClass<UEnemyTelegraphComponent>(); }

		static const USkeletalMeshComponent* ClientMask()
		{
			for (TActorIterator<AEnemyCharacter> It(FNetScene::Clients()[0], EnemyTypesTestContent::LoadTypeClass(EnemyTypesTestContent::Buffer)); It; ++It)
			{
				if (It->HasActorBegunPlay())
				{
					return DemonMaskLook::Find(**It);
				}
			}
			return nullptr;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesTypesMaskNetTest, "TypicalShooter.Enemies.Types.Mask.LateJoinerSeesItDistorted",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)
bool FEnemiesTypesMaskNetTest::RunTest(const FString& Parameters)
{
	using namespace NeoPlasmaNetTest;
	using EnemiesTypesMaskNetTest::FStage;
	const TSharedRef<FNetScene> Scene = Start(this);
	const TSharedRef<FStage> Stage = MakeShared<FStage>();
	WaitUntil(this, Scene, TEXT("A demon links where the client does not see it"), 1.0, [Stage]()
	{
		Stage->Spawn();
		Stage->Sign().Start(EEnemyTelegraphKind::Link, TNumericLimits<float>::Max());
		return true;
	});
	WaitUntil(this, Scene, TEXT("The server's mask is distorted, and the client gets the demon"), 5.0, [Stage]()
	{
		const USkeletalMeshComponent* Mask = DemonMaskLook::Find(*Stage->Demon);
		const bool bDistorted = Mask && DemonMaskLook::GetShape(*Mask) == 1.f;
		if (bDistorted)
		{
			Stage->Demon->SetReplicates(true);
		}
		return bDistorted;
	});
	WaitUntil(this, Scene, TEXT("The client has the demon"), 10.0, [this]()
	{
		const USkeletalMeshComponent* Mask = FStage::ClientMask();
		if (Mask)
		{
			TestEqual(TEXT("Distorted as soon as it is seen"), DemonMaskLook::GetShape(*Mask), 1.f);
			TestEqual(TEXT("... its cracks too"), DemonMaskLook::GetPaint(*Mask), 1.f);
		}
		return Mask != nullptr;
	});
	WaitUntil(this, Scene, TEXT("The link ends"), 1.0, [Stage]() { Stage->Sign().Cancel(); return true; });
	WaitUntil(this, Scene, TEXT("The client sees the benevolent mask"), 5.0, []()
	{
		const USkeletalMeshComponent* Mask = FStage::ClientMask();
		return Mask && DemonMaskLook::GetShape(*Mask) == 0.f && DemonMaskLook::GetPaint(*Mask) == 0.f;
	});
	Finish(Scene);
	return true;
}

#endif
