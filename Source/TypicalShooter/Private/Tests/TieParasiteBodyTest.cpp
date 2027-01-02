// The model of the tie parasite (TieParasite, "Модель и клипы") with its real blueprint: what its animation blueprint is told and that the
// clips are as long as what they show. Rules only.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimSequenceBase.h"
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Enemies/Types/TieParasiteAnimInstance.h"
#include "Enemies/Types/TieStingComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/Material.h"
#include "OfficeWorkers/OfficeWorkerKit.h"
#include "Push/PushableComponent.h"
#include "Tests/EnemyBodyBlueprint.h"
#include "Tests/TieParasiteTestFixture.h"

namespace TieParasiteBodyTest
{
	UClass* LooseClass() { return EnemyTypesTestContent::LoadTypeClass(TEXT("TieParasite")); }

	const UTieParasiteAnimInstance* AnimOf(const AEnemyTieParasite& Parasite)
	{
		return Cast<UTieParasiteAnimInstance>(Parasite.GetMesh()->GetAnimInstance());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteBodyPartsTest, "TypicalShooter.TieParasite.Body.Parts", ShootingTest::Flags)
bool FTieParasiteBodyPartsTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteBodyTest;
	const ShootingTest::FWorldFixture F(true);
	const AEnemyTieParasite* Parasite = Cast<AEnemyTieParasite>(EnemyBodyBlueprint::Spawn(F, TEXT("TieParasite")));
	EnemyBodyBlueprint::TestParts(*this, *Parasite, 0);
	EnemyBodyBlueprint::TestColliders(*this, *Parasite, {TEXT("module"), TEXT("tie_06"), TEXT("leg_fl_2"), TEXT("leg_br_2")}, {});
	const USkeletalMesh& Mesh = *Parasite->GetMesh()->GetSkeletalMeshAsset();
	TestTrue(TEXT("The cloth has its shapes"), Mesh.GetMorphTargets().Num() > 0);
	for (const UMorphTarget* Shape : Mesh.GetMorphTargets())
	{
		for (int32 Lod = 0; Lod < Mesh.GetLODNum(); ++Lod)
		{
			TestTrue(*FString::Printf(TEXT("%s is seen from afar too, LOD %d"), *Shape->GetName(), Lod), Shape->HasDataForLOD(Lod));
		}
	}
	const UMaterialInterface* Cloth = Parasite->GetMesh()->GetMaterial(0);
	TestTrue(TEXT("Its material is made for a mesh that changes its shape; else the game shows a grey one"),
		Cloth && Cloth->GetMaterial()->GetUsageByFlag(MATUSAGE_MorphTargets));
	const UTieParasiteAnimInstance* Anim = AnimOf(*Parasite);
	const AOfficeWorker* Worker = GetDefault<AOfficeWorker>(OfficeWorkersTest::LoadWorkerClass());
	if (!TestNotNull(TEXT("Its animation blueprint"), Anim) || !TestNotNull(TEXT("The kit of the workers"), Worker->GetKit()))
	{
		return false;
	}
	for (const FOfficeWorkerBody& Body : Worker->GetKit()->Bodies)
	{
		TestNotNull(*FString::Printf(TEXT("A grip for the neck of %s"), *Body.Name.ToString()), Anim->Grips.FindRef(Body.Name).Get());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTieParasiteBodyStatesTest, "TypicalShooter.TieParasite.Body.States", ShootingTest::Flags)
bool FTieParasiteBodyStatesTest::RunTest(const FString& Parameters)
{
	using namespace TieParasiteBodyTest;
	TieParasiteTest::FScene S(LooseClass());
	const UTieParasiteAnimInstance* Anim = AnimOf(*S.Parasite);
	if (!TestNotNull(TEXT("Its animation blueprint"), Anim))
	{
		return false;
	}
	S.Parasite->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; // nothing is drawn here
	S.SpawnPlayer(FVector(3000.0, 0.0, 0.0));
	AOfficeWorker* Worker = S.SpawnWorker(FVector(900.0, 0.0, 0.0));
	const auto Gets = [&](const ETieParasiteBodyState State) { return S.Until([Anim, State] { return Anim->GetBodyState() == State; }, 10.f); };
	TestTrue(TEXT("Runs to the worker"), Gets(ETieParasiteBodyState::Run));
	TestTrue(TEXT("Crouches"), Gets(ETieParasiteBodyState::Crouch));
	TestTrue(TEXT("Jumps"), Gets(ETieParasiteBodyState::Fly));
	TestTrue(TEXT("Gets on the neck"), Gets(ETieParasiteBodyState::OnNeck));
	TestFalse(TEXT("Is still sitting down"), Anim->IsSettled());
	S.F.Tick(1.f);
	TestTrue(TEXT("Holds the neck of this body"), Anim->IsSettled() && Anim->GetGrip() && Anim->GetGrip() == Anim->Grips.FindRef(Worker->GetLook().Body));
	TestEqual(TEXT("The tie hangs as an ordinary one"), Anim->GetTieWeight(), 0.f);
	TestTrue(TEXT("The aggressive worker's tie comes alive"), S.Until([Anim] { return Anim->GetTieWeight() >= 1.f; }, 15.f));

	S.Parasite->GetPushable()->StunAtOnce();
	S.F.Tick(0.1f);
	TestTrue(TEXT("Stunned: thrown on its back"), Anim->GetBodyState() == ETieParasiteBodyState::Stunned && !Anim->IsSettled());
	S.F.Tick(1.f);
	TestEqual(TEXT("The tie lies as it lies"), Anim->GetTieWeight(), 0.f);
	EnemiesTest::Hit(S.Parasite, 100000.f);
	S.F.Tick(0.1f);
	TestTrue(TEXT("Killed on its back it stays there"), S.Parasite->IsDead() && Anim->GetBodyState() == ETieParasiteBodyState::Stunned);

	const TieParasiteTest::FScene Other(LooseClass());
	const UTieParasiteAnimInstance* Standing = AnimOf(*Other.Parasite);
	Other.F.Tick(0.1f);
	EnemiesTest::Hit(Other.Parasite, 100000.f);
	Other.F.Tick(0.1f);
	TestEqual(TEXT("Killed on its legs it falls"), Standing->GetBodyState(), ETieParasiteBodyState::Dead);
	return true;
}

#endif
