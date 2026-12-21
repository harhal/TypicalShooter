// The room style folders of the run's biomes (RunBiomes R3, R4): each style mirrors the grey style of its kind — its
// own tiles, slot objects and blueprint children of the grey prefabs; cores and structures stay the shared grey ones.

#include "Run/BiomeContent.h"

#if WITH_EDITOR

#include "TypicalShooter.h"
#include "LevelGen/Rooms/LevelArenaStyle.h"
#include "LevelGen/Rooms/LevelRoomStyle.h"
#include "LevelGen/Tiles/LevelCoreTile.h"
#include "LevelGen/Tiles/LevelSlotObject.h"
#include "LevelGen/Tiles/LevelStructureTile.h"
#include "LevelGen/Tiles/LevelTileSet.h"

namespace BiomeContentImpl
{
	using namespace RunBiomeCatalogue;

	template <typename T>
	T* LoadAsset(const FString& PackagePath)
	{
		return LoadObject<T>(nullptr, *(PackagePath + TEXT(".") + FPackageName::GetShortName(PackagePath)));
	}

	const TCHAR* GetFightName(const EFight Fight)
	{
		switch (Fight)
		{
		case EFight::Ritual: return TEXT("Ritual");
		case EFight::Hellfire: return TEXT("Hellfire");
		default: return TEXT("Security");
		}
	}

	/** The grey style of the style's kind (its fight for arenas): the template of its asset and set. */
	FString GetGreyStyleName(const FStyle& Style)
	{
		switch (Style.Kind)
		{
		case EStyleKind::Corridor: return TEXT("DA_CorridorStyle_Grey");
		case EStyleKind::BigArena:
		case EStyleKind::SmallArena: return FString(TEXT("DA_ArenaStyle_")) + GetFightName(Style.Fight);
		case EStyleKind::Shop: return TEXT("DA_ShopStyle_Market");
		case EStyleKind::RewardRoom: return TEXT("DA_RewardRoomStyle_Vault");
		default: return TEXT("DA_ElevatorStyle_Grey");
		}
	}

	/** Copies every property of Source into Target (same class). */
	void CopyProperties(const UObject& Source, UObject& Target)
	{
		for (TFieldIterator<FProperty> It(Source.GetClass()); It; ++It)
		{
			if (!It->HasAnyPropertyFlags(CPF_Transient) && It->GetOwnerClass() != UObject::StaticClass())
			{
				It->CopyCompleteValue_InContainer(&Target, &Source);
			}
		}
	}

	/** The part of a grey asset's name that names the piece: DA_Tile_Wall → Wall. */
	FString GetPieceName(const UObject& Source, const TCHAR* Prefix)
	{
		FString Name = Source.GetName();
		Name.RemoveFromStart(Prefix);
		return Name;
	}

	class FStyleFolder
	{
	public:
		FStyleFolder(const FStyle& InStyle) : Style(InStyle) {}

		/** The own copy of a grey tile: DA_Tile_<Style>_<Piece> with BP_<Style>_<Piece>. */
		const ULevelTile* GetTile(const ULevelTile& Grey)
		{
			if (Grey.IsA<ULevelCoreTile>() || Grey.IsA<ULevelStructureTile>())
			{
				return &Grey;
			}
			if (const TObjectPtr<const ULevelTile>* Done = Tiles.Find(&Grey))
			{
				return *Done;
			}
			const FString Piece = GetPieceName(Grey, TEXT("DA_Tile_"));
			bool bCreated = false;
			ULevelTile* Tile = BiomeContent::LoadOrCreate<ULevelTile>(BiomeContent::GetStyleAssetPath(Style, TEXT("DA_Tile_") + Style.Name + TEXT("_") + Piece), bCreated);
			if (Tile && bCreated)
			{
				CopyProperties(Grey, *Tile);
				Tile->Prefab = GetPrefab(Grey.Prefab, Piece);
				HudAssetPackages::Save(*Tile);
			}
			Tiles.Add(&Grey, Tile);
			return Tile;
		}

		/** The own copy of a grey slot object: DA_Slot_<Style>_<Kind…>. */
		const ULevelSlotObject* GetSlotObject(const ULevelSlotObject& Grey)
		{
			const FString Piece = GetPieceName(Grey, TEXT("DA_Slot_"));
			bool bCreated = false;
			ULevelSlotObject* Object = BiomeContent::LoadOrCreate<ULevelSlotObject>(BiomeContent::GetStyleAssetPath(Style, TEXT("DA_Slot_") + Style.Name + TEXT("_") + Piece), bCreated);
			if (Object && bCreated)
			{
				CopyProperties(Grey, *Object);
				Object->Prefab = GetPrefab(Grey.Prefab, TEXT("Slot") + Piece);
				HudAssetPackages::Save(*Object);
			}
			return Object;
		}

	private:
		TSoftClassPtr<AActor> GetPrefab(const TSoftClassPtr<AActor>& Grey, const FString& Piece)
		{
			UClass* Parent = Grey.LoadSynchronous();
			const FString Name = TEXT("BP_") + Style.Name + TEXT("_") + Piece;
			const FString Folder = FPackageName::GetLongPackagePath(BiomeContent::GetStyleAssetPath(Style, Name));
			return BiomeContent::LoadOrCreateChildPrefab(Folder, Name, Parent);
		}

		const FStyle& Style;
		TMap<const ULevelTile*, TObjectPtr<const ULevelTile>> Tiles;
	};

	/** The style asset, made from its grey style: own set, the catalogue's height. */
	bool MakeStyle(const FStyle& Style)
	{
		const ULevelRoomStyle* Grey = LoadAsset<ULevelRoomStyle>(ContentLayout::GetGreyPath(GetGreyStyleName(Style)));
		const ULevelTileSet* Base = Grey ? Grey->TileSet.Get() : nullptr;
		if (!Base)
		{
			UE_LOG(LogTypicalShooter, Error, TEXT("ApplyBiomesContent: %s: no grey style %s or its set"), *Style.Name, *GetGreyStyleName(Style));
			return false;
		}
		ULevelTileSet* Set = BiomeContent::MakeStyleSet(Style, *Base);
		bool bCreated = false;
		ULevelRoomStyle* Asset = Cast<ULevelRoomStyle>(BiomeContent::LoadOrCreate(BiomeContent::GetStylePath(Style), Grey->GetClass(), bCreated));
		if (Asset && bCreated)
		{
			CopyProperties(*Grey, *Asset);
			Asset->TileSet = Set;
			Asset->Height = Style.Kind == EStyleKind::BigArena ? Style.Height : ELevelRoomHeight::OneLayer;
			HudAssetPackages::Save(*Asset);
		}
		return Asset != nullptr && Set != nullptr;
	}
}

ULevelTileSet* BiomeContent::MakeStyleSet(const RunBiomeCatalogue::FStyle& Style, const ULevelTileSet& Base)
{
	using namespace BiomeContentImpl;
	bool bCreated = false;
	ULevelTileSet* Set = LoadOrCreate<ULevelTileSet>(GetStyleAssetPath(Style, TEXT("DA_TileSet_") + Style.Name), bCreated);
	if (!Set || !bCreated)
	{
		return Set;
	}
	FStyleFolder Folder(Style);
	Set->Roles = Base.Roles;
	for (FLevelTileSetRole& Role : Set->Roles)
	{
		for (FLevelTileSetEntry& Entry : Role.Entries)
		{
			Entry.Tile = Entry.Tile ? Folder.GetTile(*Entry.Tile) : nullptr;
		}
	}
	Set->SlotObjects = Base.SlotObjects;
	for (FLevelSlotObjectEntry& Entry : Set->SlotObjects)
	{
		Entry.Object = Entry.Object ? Folder.GetSlotObject(*Entry.Object) : nullptr;
	}
	HudAssetPackages::Save(*Set);
	return Set;
}

bool BiomeContent::MakeStyles()
{
	int32 Failed = 0;
	for (const RunBiomeCatalogue::FStyle& Style : RunBiomeCatalogue::GetStyles())
	{
		Failed += BiomeContentImpl::MakeStyle(Style) ? 0 : 1;
	}
	UE_LOG(LogTypicalShooter, Display, TEXT("ApplyBiomesContent: %d room styles, %d failed"), RunBiomeCatalogue::GetStyles().Num(), Failed);
	return Failed == 0;
}

#endif
