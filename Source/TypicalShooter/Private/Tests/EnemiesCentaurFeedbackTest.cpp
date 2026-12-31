// Tests of what the centaur boss's fight sounds and looks like (BossCentaur R36, R37, R39), by the rules of its assets: neither sound
// nor particles run under -NullRHI, so the clips are asked what they play and the body where it smokes.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/AnimNotifies/AnimNotify_PlaySound.h"
#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"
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

	/** Everything set in the notify, to tell two of the same from two alike. */
	FString Describe(const UAnimNotify* Notify)
	{
		FString Text;
		for (TFieldIterator<FProperty> It(Notify ? Notify->GetClass() : nullptr); It; ++It)
		{
			It->ExportText_InContainer(0, Text, Notify, nullptr, nullptr, PPF_None);
			Text += TEXT(" ");
		}
		return Text;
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurNothingPlaysTwiceAtOnceTest,
	"TypicalShooter.Enemies.Centaur.Feedback.NothingPlaysTwiceAtOnce", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemiesCentaurNothingPlaysTwiceAtOnceTest::RunTest(const FString&)
{
	for (const UAnimSequence* Clip : EnemiesCentaurFeedbackTest::Load<UAnimSequence>(TEXT("Animations")))
	{
		TSet<FString> Played;
		for (const FAnimNotifyEvent& Event : Clip->Notifies)
		{
			const FString What = EnemiesCentaurFeedbackTest::Describe(Event.Notify);
			bool bTwice = false;
			Played.Add(FString::Printf(TEXT("%s at %.2f"), *What, Event.GetTriggerTime()), &bTwice);
			TestFalse(FString::Printf(TEXT("%s plays %s at %.2f twice"), *Clip->GetName(), *What, Event.GetTriggerTime()),
				!What.IsEmpty() && bTwice);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSoundsAreLimitedTest,
	"TypicalShooter.Enemies.Centaur.Feedback.SoundsAreLimited", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemiesCentaurSoundsAreLimitedTest::RunTest(const FString&)
{
	// A recording has no limit of its own: only what chooses between recordings is played.
	int32 Limited = 0;
	for (const USoundBase* Sound : EnemiesCentaurFeedbackTest::Load<USoundBase>(TEXT("Sounds")))
	{
		if (Sound->GetClass() == USoundWave::StaticClass())
		{
			continue;
		}
		const bool bShared = !Sound->ConcurrencySet.IsEmpty() && !Sound->ConcurrencySet.Contains(nullptr);
		TestTrue(FString::Printf(TEXT("%s: only so many at once"), *Sound->GetName()), Sound->bOverrideConcurrency || bShared);
		++Limited;
	}
	TestTrue(TEXT("The fight has sounds"), Limited > 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEnemiesCentaurSoundsVaryTest, "TypicalShooter.Enemies.Centaur.Feedback.SoundsVary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FEnemiesCentaurSoundsVaryTest::RunTest(const FString&)
{
	// A recording is never played as it is: what the fight plays chooses between several of them. The random node keeps from
	// repeating itself only when there are three or more.
	const IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	int32 Choices = 0;
	for (const USoundBase* Sound : EnemiesCentaurFeedbackTest::Load<USoundBase>(TEXT("Sounds")))
	{
		const bool bRecording = Sound->IsA<USoundWave>() && Sound->GetClass() == USoundWave::StaticClass();
		TArray<FName> Linked;
		if (bRecording)
		{
			Registry.GetReferencers(Sound->GetPackage()->GetFName(), Linked);
			for (const FName& User : Linked)
			{
				TestTrue(FString::Printf(TEXT("%s is played by a choice, not by %s"), *Sound->GetName(), *User.ToString()),
					User.ToString().Contains(TEXT("/Sounds/")));
			}
			continue;
		}
		++Choices;
		Registry.GetDependencies(Sound->GetPackage()->GetFName(), Linked);
		const int32 Recordings = Linked.FilterByPredicate([](const FName& Used)
			{ return FPackageName::GetShortName(Used).StartsWith(TEXT("S_Centaur_")); }).Num();
		TestTrue(FString::Printf(TEXT("%s has something to choose from"), *Sound->GetName()), Recordings >= 3);
	}
	TestTrue(TEXT("The fight has sounds that vary"), Choices > 0);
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
