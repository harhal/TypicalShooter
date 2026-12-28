// Texts and sizes of the combat HUD: Project Settings -> Game -> Combat HUD. Colours and fonts: HUD Style.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PowerGrid/ReceiverSlots.h"
#include "UI/Style/HudStyleSettings.h"
#include "CombatHudSettings.generated.h"

class UTexture2D;

/** Pixel hit marker: a diagonal X around the crosshair. */
USTRUCT()
struct FHitMarkerLook
{
	GENERATED_BODY()

	/** First pixel of an arm from the centre. */
	UPROPERTY(Config, EditAnywhere, Category = "Mark", meta = (ClampMin = 0))
	int32 Offset = 0;

	/** Pixels per arm. */
	UPROPERTY(Config, EditAnywhere, Category = "Mark", meta = (ClampMin = 0))
	int32 Length = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Mark", meta = (ClampMin = 1))
	int32 Thickness = 1;

	UPROPERTY(Config, EditAnywhere, Category = "Mark")
	EHudColor Color = EHudColor::Text;

	/** Extra ticks left, right, above and below. */
	UPROPERTY(Config, EditAnywhere, Category = "Mark")
	bool bTicks = false;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Combat HUD"))
class TYPICALSHOOTER_API UCombatHudSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UCombatHudSettings& Get() { return *GetDefault<UCombatHudSettings>(); }

	/** Names of the weapon / grenade / shield rows. */
	UPROPERTY(Config, EditAnywhere, Category = "Slots")
	TMap<EReceiverSlot, FText> SlotNames;

	/** Columns of a slot row: its name, its state. */
	UPROPERTY(Config, EditAnywhere, Category = "Slots", meta = (ClampMin = 0))
	float SlotNameWidth = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Slots", meta = (ClampMin = 0))
	float SlotStatusWidth = 0.f;

	/** State of a slot without power. */
	UPROPERTY(Config, EditAnywhere, Category = "Slots")
	FText NoPowerText;

	/** State of the weapon while it loads. */
	UPROPERTY(Config, EditAnywhere, Category = "Slots")
	FText ReloadText;

	/** {0} = rounds, {1} = magazine. */
	UPROPERTY(Config, EditAnywhere, Category = "Slots")
	FText MagazineFormat;

	/** State of a source that is being refilled. */
	UPROPERTY(Config, EditAnywhere, Category = "Power Sources")
	FText RefillText;

	/** {0} = charges, {1} = capacity. */
	UPROPERTY(Config, EditAnywhere, Category = "Power Sources")
	FText ChargesFormat;

	/** Frame around the bars of the slots and the power sources, px. */
	UPROPERTY(Config, EditAnywhere, Category = "Bars", meta = (ClampMin = 0))
	float BarFrame = 0.f;

	/** The hit marker fades out over this time. */
	UPROPERTY(Config, EditAnywhere, Category = "Hit Marker", meta = (ClampMin = 0, Units = "s"))
	float HitMarkerTime = 0.f;

	/** A plain hit, a weak spot, a crit. */
	UPROPERTY(Config, EditAnywhere, Category = "Hit Marker")
	FHitMarkerLook HitMark;

	UPROPERTY(Config, EditAnywhere, Category = "Hit Marker")
	FHitMarkerLook WeakSpotMark;

	UPROPERTY(Config, EditAnywhere, Category = "Hit Marker")
	FHitMarkerLook CritMark;

	/** The extra ticks of a mark: from the end of its arms, length, px. */
	UPROPERTY(Config, EditAnywhere, Category = "Hit Marker", meta = (ClampMin = 0))
	int32 MarkTickGap = 0;

	UPROPERTY(Config, EditAnywhere, Category = "Hit Marker", meta = (ClampMin = 0))
	int32 MarkTickLength = 0;

	/** The team's key card (BossArena R10): a greyscale pixel icon, its size in slate units, its tint. */
	UPROPERTY(Config, EditAnywhere, Category = "Key Card")
	TSoftObjectPtr<UTexture2D> KeyCardIcon;

	UPROPERTY(Config, EditAnywhere, Category = "Key Card", meta = (ClampMin = 0))
	float KeyCardIconSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Key Card")
	EHudColor KeyCardIconColor = EHudColor::Text;

	/** The bar of the boss the team fights (BossCentaur R27), slate units, without its frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Boss", meta = (ClampMin = 0))
	FVector2D BossBarSize = FVector2D::ZeroVector;

	/** The notch where a phase begins, as high as the bar. */
	UPROPERTY(Config, EditAnywhere, Category = "Boss", meta = (ClampMin = 0))
	float BossNotchWidth = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Boss")
	EHudFont BossNameFont = EHudFont::Tiny;

	UPROPERTY(Config, EditAnywhere, Category = "Boss")
	EHudColor BossBarColor = EHudColor::Text;

	/** A notch ahead, one whose phase has begun. */
	UPROPERTY(Config, EditAnywhere, Category = "Boss")
	EHudColor BossNotchColor = EHudColor::Text;

	UPROPERTY(Config, EditAnywhere, Category = "Boss")
	EHudColor BossPastNotchColor = EHudColor::Text;
};
