// Shows a comic of the story on its player's own machine (ChapterEnding R9): up / down page through it, confirm goes on,
// cancel skips it. The player stands still and the HUD hides, like with the other screens (ModalScreenInput). A finished
// comic stays on its last page until Close: whoever plays it decides when. Client-local UI, nothing replicated.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Story/StoryComics.h"
#include "ComicScreenComponent.generated.h"

class SComicScreen;
class UEnhancedInputComponent;
class UInputMappingContext;
struct FInputActionValue;

UCLASS(ClassGroup = (GameLoop), meta = (BlueprintSpawnableComponent))
class TYPICALSHOOTER_API UComicScreenComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UComicScreenComponent();

	/** OnFinished is called once, when the player read or skipped it all. */
	void Play(const UStoryComic& InComic, FSimpleDelegate OnFinished);
	void Close();

	void Step(int32 Direction);
	void Confirm();
	void Skip();

	/** Another screen (the pause menu) covers the comic: it takes no input until uncovered. */
	void SetCovered(bool bInCovered);

	bool IsOpen() const { return Comic != nullptr; }
	const UStoryComic* GetComic() const { return Comic; }
	const FComicReading& GetReading() const { return Reading; }
	/** The screen shown on this machine; null without a comic. */
	TSharedPtr<SComicScreen> GetScreen() const { return Screen; }

	void BindInput(UEnhancedInputComponent& Input);

	static UComicScreenComponent* Find(const AActor* Controller);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleNavigate(const FInputActionValue& Value);
	bool TakesInput() const { return Comic && !bCovered && !Reading.bFinished; }
	/** Shows where the reading is, tells the finish. */
	void Refresh();
	void SetDialogInput(bool bEnabled);

	UPROPERTY(Transient)
	TObjectPtr<const UStoryComic> Comic;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DialogIMC;

	FComicReading Reading;
	bool bCovered = false;
	FSimpleDelegate Finished;
	TSharedPtr<SComicScreen> Screen;
};
