// A comic of the story (ChapterEnding R14): its pages and the story event it is shown on.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "StoryComic.generated.h"

class UTexture2D;

USTRUCT(BlueprintType)
struct TYPICALSHOOTER_API FStoryComicPage
{
	GENERATED_BODY()

	/** None = a plain grey page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Comic")
	TObjectPtr<UTexture2D> Image;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Comic", meta = (MultiLine = true))
	FText Text;
};

UCLASS(BlueprintType)
class TYPICALSHOOTER_API UStoryComic : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Comic", meta = (Categories = "Story"))
	FGameplayTag Event;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Comic")
	TArray<FStoryComicPage> Pages;
};
