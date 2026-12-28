// A chapter of the story (ChapterEnding): who waits at the end of its runs and the event its ending stands for.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "StoryChapter.generated.h"

class AEnemyCharacter;

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UStoryChapter : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** The boss of the run's last level; none = the level's own (R2). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chapter")
	TSoftClassPtr<AEnemyCharacter> BossClass;

	/** Happens when the players leave the last level: the chapter is over (R8); required. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Chapter", meta = (Categories = "Story"))
	FGameplayTag CompletedEvent;
};
