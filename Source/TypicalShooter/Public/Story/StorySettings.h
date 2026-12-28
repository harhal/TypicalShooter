// The story's comics and their screen: Project Settings -> Game -> Story.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "StorySettings.generated.h"

class UStoryComic;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Story"))
class TYPICALSHOOTER_API UStorySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	/** Every comic of the story; each says itself on which event it is shown (ChapterEnding R14). */
	UPROPERTY(Config, EditAnywhere, Category = "Comics")
	TArray<TSoftObjectPtr<UStoryComic>> Comics;

	/** Happens on a player's first visit to the lobby, once its comic is read (ChapterEnding R15). */
	UPROPERTY(Config, EditAnywhere, Category = "Comics", meta = (Categories = "Story"))
	FGameplayTag LobbyEvent;

	UPROPERTY(Config, EditAnywhere, Category = "Comic Screen")
	int32 ComicLayer = 0;

	/** Size of a page's picture. */
	UPROPERTY(Config, EditAnywhere, Category = "Comic Screen")
	FVector2D PageSize = FVector2D::ZeroVector;

	/** {0} = the page, {1} = the number of pages. */
	UPROPERTY(Config, EditAnywhere, Category = "Comic Screen")
	FText PageFormat;

	UPROPERTY(Config, EditAnywhere, Category = "Comic Screen")
	FText Hints;

	/** Instead of the hints for a player who is done while others still read. */
	UPROPERTY(Config, EditAnywhere, Category = "Comic Screen")
	FText WaitingText;
};
