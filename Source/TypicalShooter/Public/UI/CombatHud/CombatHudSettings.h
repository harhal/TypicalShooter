// Texts and sizes of the combat HUD: Project Settings -> Game -> Combat HUD. Colours and fonts: HUD Style.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameplayTagContainer.h"
#include "UI/CombatHud/EnemyBarsLook.h"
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

/** A slot of the inventory shown after the weapons, while something works in it. */
USTRUCT()
struct FHudSlotRow
{
	GENERATED_BODY()

	UPROPERTY(Config, EditAnywhere, Category = "Slot", meta = (Categories = "Item.Role"))
	FGameplayTag Role;

	UPROPERTY(Config, EditAnywhere, Category = "Slot")
	FText Name;

	/** Says so when it can work now: for what works by itself. */
	UPROPERTY(Config, EditAnywhere, Category = "Slot")
	bool bShowReady = false;
};

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Combat HUD"))
class TYPICALSHOOTER_API UCombatHudSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return GetClass()->ClassConfigName; }

	static const UCombatHudSettings& Get() { return *GetDefault<UCombatHudSettings>(); }

	/** Columns of a slot row: its name, its state. */
	UPROPERTY(Config, EditAnywhere, Category = "Slots", meta = (ClampMin = 0))
	float SlotNameWidth = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Slots", meta = (ClampMin = 0))
	float SlotStatusWidth = 0.f;

	/** State of an item without the power it needs (ItemUpgrades R48). */
	UPROPERTY(Config, EditAnywhere, Category = "Slots")
	FText NoPowerText;

	/** Name of a weapon's heat bar; {0} = the number of its key. */
	UPROPERTY(Config, EditAnywhere, Category = "Heat")
	FText WeaponHeatFormat;

	/** The other slots, top to bottom. */
	UPROPERTY(Config, EditAnywhere, Category = "Heat")
	TArray<FHudSlotRow> SlotRows;

	/** State of a slot whose row says when it can work. */
	UPROPERTY(Config, EditAnywhere, Category = "Heat")
	FText ReadyText;

	/** State of an item that has nothing to absorb at its ports. */
	UPROPERTY(Config, EditAnywhere, Category = "Heat")
	FText NoResourceText;

	/** State of a slot that jammed or overheated and has not cooled down yet. */
	UPROPERTY(Config, EditAnywhere, Category = "Heat")
	FText JammedText;

	/** Size of a heat bar inside its frame, px: big enough to hit the overheat's window by it. */
	UPROPERTY(Config, EditAnywhere, Category = "Heat")
	FVector2D HeatBarSize = FVector2D::ZeroVector;

	/** The mark of the overheat's window on a heat bar: the width of its two edges, px. */
	UPROPERTY(Config, EditAnywhere, Category = "Heat", meta = (ClampMin = 0))
	float OverheatPostWidth = 0.f;

	/** Frame around the bars, px. */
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

	/** The map of the inventory grid (IchorAndBomb R27): a cell from its centre to a corner, px; the share of that its fill takes. */
	UPROPERTY(Config, EditAnywhere, Category = "Grid Map", meta = (ClampMin = 0))
	float MapHexSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Grid Map", meta = (ClampMin = 0, ClampMax = 1))
	float MapCellFill = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Grid Map")
	FLinearColor MapClosedColor = FLinearColor::Transparent;

	/** Of an open cell without an item. */
	UPROPERTY(Config, EditAnywhere, Category = "Grid Map")
	FLinearColor MapEmptyColor = FLinearColor::Transparent;

	/** The heat fills the cell of a slot from below. */
	UPROPERTY(Config, EditAnywhere, Category = "Grid Map", meta = (ClampMin = 0, ClampMax = 1))
	float MapHeatOpacity = 0.f;

	/** Under the map while the player is covered with NeoPlasma. */
	UPROPERTY(Config, EditAnywhere, Category = "Grid Map")
	FText PlasmedText;

	/** The team's key card (BossArena R10): a greyscale pixel icon, its size in slate units, its tint. */
	UPROPERTY(Config, EditAnywhere, Category = "Key Card")
	TSoftObjectPtr<UTexture2D> KeyCardIcon;

	UPROPERTY(Config, EditAnywhere, Category = "Key Card", meta = (ClampMin = 0))
	float KeyCardIconSize = 0.f;

	UPROPERTY(Config, EditAnywhere, Category = "Key Card")
	EHudColor KeyCardIconColor = EHudColor::Text;

	/** The bars over the enemies (push and stun R19). */
	UPROPERTY(Config, EditAnywhere, Category = "Enemy Bars", meta = (ShowOnlyInnerProperties))
	FEnemyBarsLook EnemyBars;

	/** What marks a stunned body in the custom stencil: the Stunned Stencil of M_PP_InteractionOutline, which has its colour and width. */
	UPROPERTY(Config, EditAnywhere, Category = "Enemy Bars", meta = (ClampMin = 1, ClampMax = 255))
	int32 StunnedStencil = 0;

	/** The bar of the boss the team fights (BossCentaur R27), slate units, without its frame. */
	UPROPERTY(Config, EditAnywhere, Category = "Boss", meta = (ClampMin = 0))
	FVector2D BossBarSize = FVector2D::ZeroVector;

	/** Of his stun bar under it, as wide; the rest of its look is of the bars over the enemies. */
	UPROPERTY(Config, EditAnywhere, Category = "Boss", meta = (ClampMin = 0))
	float BossStunThickness = 0.f;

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
