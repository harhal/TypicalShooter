// Tests of what the centaur boss's fight sounds and looks like (BossCentaur R36, R37, R39), by the rules of its assets: neither sound
// nor particles run under -NullRHI, so the clips are asked what they play and the body where it smokes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimNotifies/AnimNotify_PlaySound.h"
#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "Tests/EnemiesCentaurTestFixture.h"

namespace EnemiesCentaurFeedbackTest
{
	/** Loaded assets of this class in the first tier's folder of enemy content. */
	template <typename TAsset>
	TArray<TAsset*> Load(const TCHAR* Type)
	{
		TArray<FAssetData> Found;
		const FString Folder = FString::Printf(TEXT("/Game/Enemies/%s/Tier1/Common/Common"), Type);
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(*Folder, Found);
		TArray<TAsset*> Assets;
		for (const FAssetData& Data : Found)
		{
			TAsset* Asset = Data.AssetName.ToString().Contains(TEXT("Centaur")) ? Cast<TAsset>(Data.GetAsset()) : nullptr;
			if (Asset)
			{
				Assets.Add(Asset);
			}
		}
		return Assets;
	}

	/** The moments at which the clip plays a sound. */
	TArray<float> SoundsOf(const UAnimSequence& Clip)
	{
		TArray<float> Times;
		for (const FAnimNotifyEvent& Event : Clip.Notifies)
		{
			const UAnimNotify_PlaySound* Sound = Cast<UAnimNotify_PlaySound>(Event.Notify);
			if (Sound && Sound->Sound)
			{
				Times.Add(Event.GetTriggerTime());
			}
		}
		Times.Sort();
		return Times;
	}

	const UAnimSequence* FindClip(const TArray<UAnimSequence*>& Clips, const TCHAR* Name)
	{
		UAnimSequence* const* Clip = Clips.FindByPredicate([Name](const UAnimSequence* Each)
			{ return Each->GetName() == FString(TEXT("A_Centaur_")) + Name; });
		return Clip ? *Clip : nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurClipsAreHeardTest, "TypicalShooter.Enemies.Centaur.Feedback.ClipsAreHeard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemiesCentaurClipsAreHeardTest::RunTest(const FString&)
{
	using namespace EnemiesCentaurFeedbackTest;
	const TArray<UAnimSequence*> Clips = Load<UAnimSequence>(TEXT("Animations"));
	for (const TCHAR* Name : {TEXT("Swing"), TEXT("SwingAgain"), TEXT("Strike"), TEXT("Lift"), TEXT("Brace"), TEXT("Salvo"), TEXT("Stow"),
		TEXT("Paw"), TEXT("Brake"), TEXT("WallHit"), TEXT("Stun")})
	{
		const UAnimSequence* Clip = FindClip(Clips, Name);
		TestTrue(FString::Printf(TEXT("%s is heard"), Name), Clip && !SoundsOf(*Clip).IsEmpty());
	}
	for (const UAnimSequence* Clip : Clips)
	{
		for (const FAnimNotifyEvent& Event : Clip->Notifies)
		{
			const UAnimNotify_PlaySound* Sound = Cast<UAnimNotify_PlaySound>(Event.Notify);
			TestTrue(FString::Printf(TEXT("%s plays something"), *Clip->GetName()), Event.Notify && (!Sound || Sound->Sound));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurHoovesAreHeardTest, "TypicalShooter.Enemies.Centaur.Feedback.HoovesAreHeard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemiesCentaurHoovesAreHeardTest::RunTest(const FString&)
{
	using namespace EnemiesCentaurFeedbackTest;
	const TArray<UAnimSequence*> Clips = Load<UAnimSequence>(TEXT("Animations"));
	// At a walk the diagonal hooves land together: at least two steps are heard; the gallop beats as four feet.
	const UAnimSequence* Walk = FindClip(Clips, TEXT("Walk"));
	const UAnimSequence* Gallop = FindClip(Clips, TEXT("Gallop"));
	TestTrue(TEXT("Both gaits"), Walk && Gallop);
	TestTrue(TEXT("The walk is heard step by step"), Walk && SoundsOf(*Walk).Num() >= 2);
	TestTrue(TEXT("The gallop beats faster"), Walk && Gallop && SoundsOf(*Gallop).Num() > SoundsOf(*Walk).Num());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSoundsFadeWithDistanceTest,
	"TypicalShooter.Enemies.Centaur.Feedback.SoundsFadeWithDistance", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemiesCentaurSoundsFadeWithDistanceTest::RunTest(const FString&)
{
	const TArray<USoundBase*> Sounds = EnemiesCentaurFeedbackTest::Load<USoundBase>(TEXT("Sounds"));
	TestFalse(TEXT("The boss has sounds"), Sounds.IsEmpty());
	for (const USoundBase* Sound : Sounds)
	{
		TestNotNull(*FString::Printf(TEXT("%s fades"), *Sound->GetName()), Sound->AttenuationSettings.Get());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurTankHolesSmokeTest, "TypicalShooter.Enemies.Centaur.Feedback.TankHolesSmoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemiesCentaurTankHolesSmokeTest::RunTest(const FString&)
{
	const ShootingTest::FWorldFixture F(true);
	AEnemyCentaur* Boss = CentaurTest::Spawn(F, false);
	if (!TestNotNull(TEXT("The boss"), Boss))
	{
		return false;
	}
	F.Tick(0.2f);
	for (const TCHAR* Side : {TEXT("Left"), TEXT("Right")})
	{
		const UFXSystemComponent* Smoke = FindObjectFast<UFXSystemComponent>(Boss, *FString::Printf(TEXT("Tank%sSmoke"), Side));
		if (TestNotNull(*FString::Printf(TEXT("The smoke of the tank, %s"), Side), Smoke))
		{
			TestNotNull(TEXT("It has an effect"), Smoke->GetFXSystemAsset());
			TestFalse(TEXT("A whole tank does not smoke"), Smoke->bAutoActivate);
			TestTrue(TEXT("It comes from its tank"), Smoke->GetAttachParent()
				&& Smoke->GetAttachParent()->GetName().StartsWith(FString::Printf(TEXT("Tank%s"), Side)));
		}
	}
	return true;
}

#endif
