# Настройки биома: тема, стили комнат

**Статус:** 🟢 готово, влито в `main`: тема, стили комнат с высотой, 14 ролей тайлов и 5 видов объектов слотов,
уровень без обычных комнат; переименование `ULevelArenaStyle` отложено.

> **Генераторы удалены (2026-12-21, [RemoveGenerators.md](RemoveGenerators.md)).** Коммандлеты `-run=Apply*Content` /
> `ImportHudAssets` и их `.cpp`, упомянутые ниже, больше не существуют: ассеты, которые они создали, правятся руками в
> редакторе. Упоминания — история того, как ассеты появились.

## Что это
Чистка настроек генерации. Сейчас ассет биома (`ULevelBiome`) смешивает четыре вещи: вид, запасные префабы,
классы акторов и числа генерации. После переработки в биоме остаются только имя, иконка, лут, тема и стили комнат.
Вид уровня описывает отдельный ассет **темы**. Каждая комната (и коридоры) берёт свой **стиль**: тайлы, опциональное
ядро, оверрайды материалов, противники. Числа генерации и классы по умолчанию переезжают в Project Settings.

## Требования
- R1. `ULevelBiome` содержит только: `DisplayName`, `Icon` (вместо `SignColor`), `RewardContainers`, `ShopLootTable`, `Theme` (ассет темы),
  `Rooms`. Удалены: `SignColor`, `LootLevel`, `ContainerClass`, встроенный `Theme`, `Style`.
- R2. Табличка выхода показывает иконку биома, в который ведёт выход (вместо цвета). Цвет таблички берётся из стиля HUD.
- R3. `FLevelParams::RewardTable` удалён (он не читался). Контейнеры наград — `RewardContainers` биома ([LootGeneration](LootGeneration.md) R13), предмет
  магазина — `ShopLootTable`.
- R4. **Тема** `ULevelTheme` (бывший `ULevelTileStyle`, со всеми ссылками) — ассет с полями:
  - `ThemeMaterial` — один мастер-материал темы с её цветами (параметры `Theme.*`). Его получают части тайлов без
    своего материала (кроме компонентов с тегом `LevelTheme.Keep`). Материалы по ролям из `FLevelVisualTheme` уходят;
  - настройки скайбокса;
  - освещение от ламп: параметры света (цвет / яркость / радиус) для каждого вида лампы `ELevelLampKind` (потолочная,
    бэкрумс: свет из вентиляции или из пространства за нишей, …) плюс оттенок направленного света;
  - тайл двери: класс-наследник `ALevelDoor`, обязан поддерживать все `ELevelDoorState`.
- R4a. Лампы расставляются в префабах тайлов маркерами (`ULevelLampComponent`, вид `ELevelLampKind`). При сборке уровня
  маркер становится светом с параметрами своего вида из темы. Бэкрумс-лампа — один из видов.
- R5. `Rooms` биома содержит только: `ShopStyle`, `ElevatorStyle` (вход, главный выход, бонусный лифт), `CorridorStyle`,
  `RewardRoomStyle`, `BossArenaStyle` ([BossArena](BossArena.md) R6), `SmallArenaStyles` и `BigArenaStyles` — у двух последних списки **с весами**, выбор по сиду уровня.
  Удалены: запасные префабы (`Floor`, `KindFloors`, `Ramp`, `Wall`, `Doorway`, `Stripe`, `DoorStripe`, `Chamfer`,
  `Railing`, `Grate`, `CorridorWallDecor`), `ArenaWavePool`, `NormalRoomStyles`, `StyleOverrides`, `TileSet` биома.
- R6. **Стиль комнаты** `ULevelRoomStyle` (бывший `ULevelArenaStyle`) содержит: набор тайлов с ролями, опциональное
  ядра (роль `Core` в наборе тайлов, с весами; 2026-12-15: не отдельное поле стиля), опциональные оверрайды материалов (по ролям тайлов: заданный материал заменяет
  материалы тайлов этой роли, кроме `LevelTheme.Keep`; без смешивания, `BlendWeight` удаляется). Подклассы добавляют своё:
  - стиль арены: ссылка на ассет противников (R6a, обязательна), класс укрытия, триггеры пазлов, варианты вида разрушаемого триггера;
  - стиль магазина: класс витрины, число батарей, есть ли душа, диапазоны цен (без своей таблицы предмета);
  - стиль лифта: ничего своего (босс — в ассете яруса, [BossArena](BossArena.md) R6);
  - стиль коридоров: класс лифта-платформы.
- R6a. Противники — отдельный ассет `ULevelEncounter`: пул врагов (класс, вес, стоимость, с какого уровня), число волн,
  кривая бюджета волны, максимум врагов в волне. Один ассет можно использовать в нескольких стилях. Ссылка есть
  только у стиля арены и обязательна: без неё — ошибка валидации. Босс не отсюда: он задан в ярусе биома, поэтому
  стилю арены босса ссылка не нужна.
- R6b. Бой бывает только на аренах. Тайлы точек спавна ставятся только на арены: их нет в наборе стиля арены — ошибка
  валидации, они есть в наборе другого стиля — предупреждение. Головоломка вне арены (комната с наградой у коридора)
  после решения боя не начинает (`FollowUp` = нет).
- R7. Ядро выбирает сам стиль, а не наоборот: `ULevelCoreTile::Styles`, `Weight` и `RoomKinds` удалены. Комната берёт
  ядро только из записей роли `Core` набора тайлов своего стиля (вес = вес записи, шанс — `FLevelCoreChances` по виду
  комнаты); нет таких записей — без ядра. Магазин берёт тайл роли `Shop` (он есть всегда, [TileActor](TileActor.md)). Точка награды у ядер наградной комнаты проверяется по биому
  (`LevelTileValidation::CheckBiome`).
- R8. Роль, для которой в наборе тайлов стиля нет тайла, — ошибка валидации стиля (`IsDataValid`,
  `-run=ValidateLevelTiles`). В рантайме такой кусок не спавнится, в лог пишется предупреждение.
- R9. Project Settings → Game → Level Generation (`ULevelGenSettings`) получает: класс наградного контейнера, уровень
  лута вне забега, класс механизма, класс актора пазла, числа ниш коридоров (`CorridorDecor*`), долю длины укрытия.
- R10. Генератор больше не создаёт обычные комнаты (`ELevelRoomKind::Normal`). Зоны состоят из коридоров и арен,
  высокие комнаты поднимаются только из больших арен. Наградные комнаты отходят от коридоров и арен.
- R10a. Высота комнаты — настройка её стиля (`ULevelRoomStyle::Height`, `ELevelRoomHeight`: один слой / высокая —
  воздух над полом / два слоя — антресоль и рампа). План сначала выбирает большой арене запись стиля из списка биома
  (по весам) и ставит арену так высоко, как велит стиль; не нашлось места — арена в один слой. Выбор строителя по стилю
  совпадает с выбором плана. Глобальные `TallRoomChance` / `TwoLayerArenaShare` удалены.
- R11. Весь контент (биомы Test / Foundry / Slums, стили, темы) пересоздан commandlet-ами по новой схеме. `Run.Flow`,
  `LevelRooms.Flow`, `LevelStructures.Flow`, `ArenaPuzzles.Flow` зелёные.
- R12. Форма уровня (число и размеры арен, шансы, двери, укрытия, головоломки, шаги редкости, антресоли) — ассет
  `ULevelLayoutProfile`, на него ссылается уровень забега (`FRunLevel::LayoutProfile`), а не биом. Уровень забега без
  профиля — проблема валидатора забега; профиль, по которому уровень не помещается, — ошибка валидации.
- R13. Всё, что генератор ставит на уровень, берётся из набора тайлов стиля комнаты; серых подмен в коде нет. Нет тайла
  роли — место остаётся пустым (предупреждение в логе), а валидация сообщает об этом как об ошибке.

Уточнено 2026-12-16 (R14–R19):
- R14. **Прямота коридоров** (`StraightChance`) — свойство стиля коридора.
- R15. **Ключи** механизмов генератор не выдаёт: души и батареи игрок приносит сам (лут, магазин). Контейнеров в коридорах нет.
- R16. **Переход между слоями** — тайл роли `Elevator`. Лифт-платформа (`ALevelLift`, роль `Lift`, доля `LiftShare`)
  удалён: на каждом переходе — тайл этой роли.
- R17. **Награда** — ревард поинт комнаты: генератор сообщает ему, что выдать (класс контейнера, уровень, сид, редкость), событие
  комнаты (бой, головоломка) **активирует** его, а контейнер он выдаёт по своей логике. Роли `Container` нет;
  `RewardPoint` обязателен для арен и комнат наград. Лифты наград не выдают: особая награда — на арене
  босса ([BossArena](BossArena.md) R7).
- R18. **Объекты слотов** — отдельная от тайлов сущность `ULevelSlotObject` (вид слота + префаб): три вида триггеров,
  механизм. Набор стиля держит их отдельным списком с весами; тайлом они не считаются.
- R19. Объект слота встаёт только в слот своего вида (`ULevelSlotComponent` в префабе тайла), а не по отступам из кода.
  Лампы питания — не объект слота, а часть самого элемента ([TileStates](TileStates.md) R38b–R38e). Слот механизма — на двери (обход) и на тайлах / ядрах (головоломка). Нет слота —
  объекта нет: дверь обхода становится неисправной, головоломка подбирается под имеющиеся слоты (LevelGenerationRules B8, B9).
- R20. **Ниши — варианты тайла скоса** (`Chamfer`) в коридорах, со слотом под любой триггер или механизм. Стены и пол
  слотов не получают (решение пользователя 2026-12-16).

**Вне рамок:** новые визуальные ассеты (скайбокс и лампы — серые заготовки по умолчанию); баланс противников; новые биомы.

**Открытые вопросы:** нет (2026-12-14: ThemeMaterial — один мастер-материал; оверрайды стиля заменяют материалы тайла;
бэкрумс-лампы — вид ламп, которые расставляются в тайле).

## Переработка наборов тайлов (согласовано 2026-12-15)
- `ULevelTileSet` хранит записи выбора, сгруппированные по роли; вес принадлежит записи, вероятность в редакторе
  показывается как вес записи / сумму весов её роли.
- Роли: `Floor`, `Wall`, `Door` (с рамой, [TileActor](TileActor.md) R15), `Cover`, `Pillar`, `Chamfer`, `Core`, `SpawnPoint`, `RewardPoint`, `Elevator`, `Exit`.
  `Elevator` используется для рамп и лифтовых конструкций. `Exit` — актёр перехода, только в наборе тайлов лифта.
- Тайл — класс актёра `ALevelTileActor` ([TileActor](TileActor.md)), веса и фильтров у него нет; выбор тайла определяется группой
  роли и весом записи.
- Префаб тайла — специальный актёр с предпросмотром границ. При генерации он получает материал темы, оверрайды стиля,
  параметры соседних тайлов и детерминированный seed с учётом позиции и уровня.

**План итераций:**
- [x] T1. Роли тайлов и записи с весом в `ULevelTileSet`; вероятности в редакторе набора (`FLevelTileSetRole::GetChance`
  = вес / сумма годных записей роли, те же шансы, что у `LevelTiles::Pick`; столбец Chance) — тест:
  `TypicalShooter.LevelTiles.SetChance`.
- [x] T2a. Перенести вес в запись тайлсета, удалить вес и фильтры из `ULevelTile`, обновить подбор и проверки.
- [x] T2b. Сократить enum до 11 ролей и перенести поведение старых ролей в актёр тайла/контекст размещения
  (2026-12-15: вариант места `ELevelTileVariant` в `FLevelTileContext` — `Overlook` для стены над обрывом, `Grate`
  для пола-решётки; серые стена / пол перестраиваются сами (`HandleTileContext`), арт-кит только в `Default`; подбор
  только по роли; `ALevelRailing` / `ALevelGrate` и `DA_Tile_Grate` удалены, редиректы классов на серые стену / пол —
  тесты: `TypicalShooter.LevelTiles.PrefabVariants`, `BiomePrefab`, `LevelRooms.Build.Vertical`, `Grate.Collision`). Генерация Decor/CornerDecor удалена;
  puzzle-slot сбор ищет слоты на любом размещённом тайле, укрытии и ядре. Стеновые ниши и отдельные нишевые пропсы удалены.
- [x] T3. Специальный актёр префаба тайла (`ALevelTileActor`) и редакторский предпросмотр границ (коробка; с 2026-12-24 — линии,
  [TileActor](TileActor.md)) — тест: `TypicalShooter.LevelTiles.TileContext`.
- [x] T4. Контекст генерации тайла (`FLevelTileContext`): тема, оверрайды, соседи и seed от уровня/позиции,
  `OnTileContextApplied` / `HandleTileContext` — тест: `TypicalShooter.LevelTiles.TileContext`.
- [x] T5. Роль `Exit` в лифтовых наборах: сборщик ставит выход из набора стиля лифта; у трущоб
  свой набор лифта с `DA_Tile_Exit`; `LevelTileValidation::CheckBiome` предупреждает о лифте без `Exit` и о `Exit` в других
  стилях — тесты: `TypicalShooter.LevelTiles.ExitTileBuilt`, `BiomeExitTiles`, `Run.SlumsFirstLevel` (удалён 2026-12-20).

В `ULevelTileSet` группы ролей и записи с весом — основной путь подбора; редактор показывает нормализованную
вероятность каждой записи внутри её роли. Плоский список временно остаётся как резерв для ещё не мигрированного
контента; в нём кандидаты имеют одинаковый вес. Ограничения комнаты и высоты больше не фильтруют обычные тайлы.

## Структура данных (введена и подключена 2026-12-15)
Данные и их связи; кто их читает — в «Как устроено».

```mermaid
graph LR
  Run[URunDefinition] -->|FRunLevel.Biomes| Biome[ULevelBiome]
  Biome --> Loot[ULootTable]
  Biome --> Theme[ULevelTheme]
  Biome -->|Rooms| Corr[ULevelCorridorStyle]
  Biome --> Elev[ULevelElevatorStyle]
  Biome --> Shop[ULevelShopStyle]
  Biome --> Reward[ULevelRoomStyle]
  Biome -->|weighted| Arena[ULevelArenaStyle]
  Corr & Elev & Shop & Reward & Arena -.is a.-> Room[ULevelRoomStyle]
  Room --> TileSet[ULevelTileSet] --> Tile[ALevelTileActor subclass]
  TileSet --> Core[ALevelCoreTileActor subclass]
  Room --> Enc[ULevelEncounter]
  Theme --> Door[ALevelDoor subclass]
  Tile -->|with| Lamp[ULevelLampComponent]
  Settings[ULevelGenSettings] -.defaults.-> Biome
```

### Биом
```cpp
UCLASS() class ULevelBiome : public UPrimaryDataAsset
{
    FText DisplayName;
    TObjectPtr<UTexture2D> Icon;                   // was SignColor
    TObjectPtr<const ULevelRewardContainers> RewardContainers;
    TObjectPtr<const ULootTable> ShopLootTable;
    TObjectPtr<const ULevelTheme> Theme;           // was inline FLevelVisualTheme + Style
    FLevelBiomeRooms Rooms;                        // was FLevelRoomsBiome
};

USTRUCT() struct FLevelBiomeRooms
{
    TObjectPtr<const ULevelCorridorStyle> CorridorStyle;
    TObjectPtr<const ULevelElevatorStyle> ElevatorStyle;   // entrance, main exit, bonus elevator
    TObjectPtr<const ULevelShopStyle> ShopStyle;
    TObjectPtr<const ULevelRoomStyle> RewardRoomStyle;
    TArray<FLevelArenaStyleEntry> SmallArenaStyles;         // {TObjectPtr<const ULevelArenaStyle> Style; float Weight;}
    TArray<FLevelArenaStyleEntry> BigArenaStyles;
};
```

### Тема (`ULevelTileStyle` → `ULevelTheme`, redirect)
```cpp
UCLASS() class ULevelTheme : public UPrimaryDataAsset
{
    TSoftObjectPtr<UMaterialInterface> ThemeMaterial;  // one master material, colours as Theme.* parameters
    FLevelThemeColors Colors;                          // optional Base / Accent / Emissive (bBaseColor ... as now)
    FLevelSkySettings Sky;                             // sky material + optional zenith / horizon colours
    TOptional-like bool bLightTint + FLinearColor LightTint;   // directional light
    TArray<FLevelLampLight> Lamps;                     // light of each lamp kind
};

UENUM() enum class ELevelLampKind : uint8 { Ceiling, Wall, Backrooms /* vent / behind a niche */ };

USTRUCT() struct FLevelLampLight
{
    ELevelLampKind Kind;
    FLinearColor Color;
    float Intensity;            // lm
    float AttenuationRadius;    // cm
    bool bCastShadows;
};

/** Marker in a tile prefab: becomes a point light of its kind from the theme. */
UCLASS() class ULevelLampComponent : public USceneComponent { ELevelLampKind Kind; };
```

### Стили комнат
```cpp
/** Reward room as is; base of the other styles. */
UCLASS() class ULevelRoomStyle : public UPrimaryDataAsset
{
    TObjectPtr<const ULevelTileSet> TileSet;              // its Core entries are the only cores its rooms take
    TArray<FLevelMaterialOverride> MaterialOverrides;    // {ELevelTileRole Role; TSoftObjectPtr<UMaterialInterface> Material;}
    ELevelRoomHeight Height;                             // OneLayer / Tall / TwoLayer: big arenas only (R10a)
    TObjectPtr<const ULevelEncounter> Encounter;         // optional: none = no fight
};

UCLASS() class ULevelArenaStyle : public ULevelRoomStyle      // the class name stays: the arena assets keep it
{
    TArray<FArenaDestructibleVariant> DestructibleVariants;
};

UCLASS() class ULevelShopStyle : public ULevelRoomStyle
{
    int32 BatteryOffers; bool bSoulOffer;
    FShopPriceRange ItemPrice, BatteryPrice, SoulPrice;          // the item comes from the biome's ShopLootTable
};

UCLASS() class ULevelElevatorStyle : public ULevelRoomStyle {};
UCLASS() class ULevelCorridorStyle : public ULevelRoomStyle {};

/** Enemies of a fight; shared by styles. */
UCLASS() class ULevelEncounter : public UPrimaryDataAsset
{
    TArray<FLevelEncounterEnemy> Enemies;   // was FLevelArenaEnemy {EnemyClass, Weight, Cost, MinLevel}
    int32 MinWaves, MaxWaves;
    FRuntimeFloatCurve WaveBudget;
    int32 MaxEnemiesPerWave;
};
```

### Project Settings (`ULevelGenSettings`)
```cpp
int32 DefaultLootLevel;                                 // done (iteration 1)
float CoverLengthShare;                                 // removed: cover runs corner to corner (TileOccupancy R8)
TSoftObjectPtr<ULevelTileSet> TemplateTileSet;          // parent of new tile prefabs, the style editor's mini layout
```

### Удалено
- `FLevelRoomsBiome` целиком: запасные префабы, `KindFloors`, `ArenaWavePool`, `NormalRoomStyles`, `StyleOverrides`,
  `TileSet` биома, классы акторов (переехали выше), `FLevelShopBiome::ItemTable`.
- `FLevelVisualTheme` с материалами по ролям, `LevelVisualTheme::Blend`, `FLevelRoomStyleOverride`, у стиля `Theme` /
  `TileStyle` / `BlendWeight`.
- `ULevelCoreTile::Styles`, `FLevelCoreStyle`.

- Обычные комнаты (R10): генератор их не строит; `NormalSize`, `CorridorChance`, `Cores.Normal` удалены, а с ними
  и сам `ELevelRoomKind::Normal` (2026-12-21; по умолчанию у блока теперь `Corridor`, редирект в `DefaultEngine.ini`).
- `ULevelTile::RoomKinds` и `Layers`: категория комнаты задаётся выбранным стилем, высоту обрабатывает актёр тайла.
- `TallRoomChance`, `TwoLayerArenaShare` (R10a).

## План итераций
- [x] 1. Удалить `FLevelParams::RewardTable`. `ContainerClass`, `LootLevel` → `ULevelGenSettings` — тесты:
  `TypicalShooter.LevelRooms.RewardPoint`, `TypicalShooter.Run.Build.LootLevelFromRun`
- [x] S. **Структура данных целиком** (2026-12-15, вместо пунктов 2, 6, 11, 12 и данных 4, 5, 7–10, 14): `ULevelTheme`
  (`DA_Theme_*`, redirect с `ULevelTileStyle`), `ULevelRoomStyle` + подклассы арены / магазина / лифта / коридора,
  `FLevelBiomeRooms`, иконка биома, классы механизма / пазла, ниши коридоров и доля укрытия в `ULevelGenSettings`;
  контент пересоздан (`DA_CorridorStyle_Grey`, `DA_ElevatorStyle_Grey`, `DA_ShopStyle_Market`, `DA_RewardRoomStyle_Vault`,
  `Slums/Styles/*_Slums`), старые `DA_TileStyle_*` / `DA_RoomStyle_*` удалены. Тесты переписаны под новые поля
  (фикстура `Tests/LevelBiomeTestFixture.h`). Ниже пункты 4, 5, 7–10, 13, 14 — только поведение.
- [x] 2. Числа ниш коридоров и доля укрытия → `ULevelGenSettings` — тесты: существующие `LevelRooms.*` (рефакторинг)
- 3. (отложено, в «Открытых задачах») Переименование `ULevelArenaStyle` → `ULevelRoomStyle`, `FLevelArenaStyleEntry` → `FLevelRoomStyleEntry`
  (CoreRedirects) — тесты: существующие (рефакторинг)
- [x] 3a. Противники стиля → ассет `ULevelEncounter` (R6a) — тесты: `TypicalShooter.Run.Encounter.*`,
  `TypicalShooter.Run.Build.ArenaStyles`, `TypicalShooter.Enemies.Types.Content`
- [x] 4. Ядра из набора тайлов стиля комнаты (роль `Core`, вес записи; поле `ULevelRoomStyle::Core`, `ULevelCoreTile::Weight`
  / `RoomKinds` удалены). Контент: у каждого стиля свой набор (`DA_TileSet_<стиль>`, у трущоб `Slums/Tiles/DA_TileSet_Slums_<стиль>`)
  с ядрами каталога `LevelGreyCores` по полю `Style`, иначе по виду комнаты — тесты: `TypicalShooter.LevelCores.Place` / `Built`,
  `TypicalShooter.LevelTiles.BiomeRewardCores` (`LevelTiles.SlumsCores` удалён вместе с трущобами, 2026-12-21)
- [x] 5. Оверрайды материалов стиля по ролям (заменяют материалы тайла) вместо `Theme` / `TileStyle` / `BlendWeight`,
  удалить `StyleOverrides` — тест: `TypicalShooter.Run.RoomStyles.Material` (`LevelRoomStyles::GetMaterial`)
- [x] 6. `ULevelTileStyle` → `ULevelTheme` (redirect). В биоме `Theme` = ассет, удалить встроенную тему и `Style` — тест:
  `TypicalShooter.LevelTiles.Theme*`
- [x] 7. Тема: `ThemeMaterial` (один мастер-материал + цвета) вместо материалов по ролям — тесты:
  `TypicalShooter.Run.RoomStyles.Material` (структурные роли без оверрайда), `Run.Build.ThemeApplied`
- [x] 8. Тема: тайл двери (класс из темы вместо `DoorClass` биома) — тест: `TypicalShooter.LevelRooms.ThemeDoor` (с п. 18 — `LevelTiles.DoorTiles`)
- [x] 9. Маркеры ламп в тайлах (`ULevelLampComponent`, `ELevelLampKind`, включая бэкрумс) + свет по видам из темы
  + оттенок направленного света — тест: `TypicalShooter.LevelRooms.ThemeLamps` (`FLevelPieceSpawner::ApplyLamps`:
  точечный свет вида на каждом маркере куска, ядра и тайла точки; вид без записи в теме — без света). Сделан только код:
  в контенте ламп нет, см. «Открытые задачи»
- [x] 10. Тема: скайбокс — тест: `TypicalShooter.LevelRooms.ThemeSky` (`ALevelRoomsBuilder::ApplySky`: сфера неба
  `SM_SkySphere` вокруг уровня, без коллизии и теней, с экземпляром `SkyMaterial`; цвета зенита / горизонта — в
  параметры `ZenithColor` / `HorizonColor`; без материала сфера скрыта, остаётся небо карты)
- [x] 11. Подклассы стилей: арена (укрытие, триггеры), магазин (витрина, цены), лифт (босс), коридоры (лифт-платформа).
  Механизм и актор пазла → `ULevelGenSettings` — отдельного теста нет
- [x] 12. Новый `Rooms` биома (R5), удалить запасные префабы, `ArenaWavePool`, тайлсет биома; валидация ролей (R8) — тесты:
  `TypicalShooter.LevelTiles.StyleRoles`; отдельного теста стилей биома нет. `LevelTileValidation::CheckStyle`:
  ошибка без набора и без годного тайла пола / стены / двери / скоса / лифта (у арен ещё укрытия), в `IsDataValid` стиля
  и `-run=ValidateLevelTiles`; в уровне такой кусок не ставится, `FLevelPieceSpawner` пишет предупреждение раз на роль.
  Роль `Exit` получила свои рамки (клетка от пола до слоя, тест `TypicalShooter.LevelTiles.ExitEnvelope`). Из Content
  удалены старые наборы `DA_TileSet_Arena*` / `DA_TileSet_ElevatorStyle_Grey` и тайлы, на которые ничего не ссылается
  (полосы, ниши, перила, декор, полы по видам комнат); `ValidateLevelTiles` — 0 ошибок, 0 предупреждений.
- [x] 13. Генератор без обычных комнат (R10): сначала обновить тесты раскладки — тест: `TypicalShooter.LevelRooms.TallOnlyBigArenas` (был `NoNormalRooms`, пока вид существовал)
  (зоны растут только коридорами; высокими бывают только большие арены; ключи механизмов — в коридорах; боковые комнаты
  с наградой — от коридоров, у арен — свои; балконы — только коридоры; `NormalSize`, `CorridorChance` и шанс ядра
  обычной комнаты удалены; двухслойная арена сначала ищет место, где встаёт в два слоя — 54 из 80 вместо ~40)
- [x] 13a. Высота комнаты из стиля (R10a) — тесты: `TypicalShooter.LevelRooms.StyleHeight`, `StyleHeightPick`
  (`FLevelRoomsParams::BigArenaStyles` строитель заполняет из `BigArenaStyles` биома (`LevelRoomStyles::GetArenaOptions`,
  едет к клиентам в `BuildInfo.Rooms`); `BuildPlan` выбирает запись (`FLevelBlock::StyleEntry` / `Height`), двухслойной
  и высокой арене ищет коридор, где она встаёт (`PlaceRaisedArena`), `RaiseTallRooms` поднимает только арены высокого
  стиля; `LevelRoomStyles::Pick` берёт запись плана. Контент: Security — высокая, Ritual — два слоя, Hellfire — один
  слой. `ArenaPuzzles.Flow`: игрок ищет свободное место у кнопки и чистую линию огня до мишени, обходя её по кругу)
- [x] 13b. Точки спавна только на аренах, головоломки коридоров без продолжения (R6b) — тесты:
  `TypicalShooter.LevelCores.PointTiles` (блок боя = арена), `TypicalShooter.LevelRooms.SidePuzzleNoFollowUp`
- [x] 13c. `Encounter` только у стиля арены (из `ULevelRoomStyle` в `ULevelArenaStyle`), он и тайл спавна обязательны; в наборах
  остальных стилей остались только роли, которые в их комнатах ставятся (`IsPlacedIn` в `ApplyLevelTilesContent.cpp`:
  без укрытий, колонн и тайлов спавна, у коридоров и лифтов ещё без подиума награды) — тесты: `TypicalShooter.LevelTiles.StyleRoles`, `CheckSet`
- [x] 14. Иконка биома на табличке выхода вместо `SignColor` — тест: `TypicalShooter.LevelGen.ExitSignIcon`
  (`ALevelExit::GetBiomeIcon`: пиксельная голограмма сбоку от таблички, цвет таблички; без иконки / конец забега — скрыта;
  биомам пока даны иконки предметов: Test Halls — Core, Foundry — Sulfur, Slums — Chrome, NightClub — Blood)
- [x] 15. Контент: commandlet-ы пересоздают биомы / стили / темы, полный прогон PIE-флоу, документы LevelRooms / Run /
  LevelTiles / SlumsBiome / LevelStructures / ArenaPuzzles / LevelGenerationRules + CLAUDE.md (2026-12-15: контент
  пересоздан, `ValidateLevelTiles` 0 ошибок; в рендерящем редакторе зелёные `Run.Flow`, `LevelRooms.Flow`,
  `LevelStructures.Flow`, `ArenaPuzzles.Flow`, `StateIndicators.Flow`, `LevelTiles.WorkshopFlow`,
  `LevelTileEditor.Screenshots`, `HudStyle.Flow`, `Interaction.ListScroll` / `ListWidget`, `Enemies.Coordination.Flow`
  (отдельно); документы переписаны под новую схему, в требованиях старых фич — пометки о замене)

- [x] 16. Профиль раскладки (R12): `ULevelLayoutProfile` на уровне забега, `Rooms` строителя больше не правится на
  акторе; надбавки усилий головоломок (`FArenaPuzzleEfforts`) и числа двухслойных арен (`FLevelTwoLayerParams`) — в
  параметрах — тесты: `TypicalShooter.Run.Layout.*`, `TypicalShooter.Run.Data.Validate`

- [x] 17. Без серых подмен (R13): люк спавна, перила / решётка, укрытие, выход — только тайлы набора;
  `ULevelArenaStyle::CoverClass` удалён; арена без `Pillar`, лифт без `Exit`, укрытие не `ALevelCover` — ошибки — тесты:
  `TypicalShooter.LevelTiles.NoStandIns`, `BiomePrefab`, `BiomeExitTiles`, `StyleRoles`
- [x] 18. Роли `Door` (вместо `ULevelTheme::DoorClass`), `Lift` (вместо `ULevelCorridorStyle::LiftClass`), `ElevatorCab` —
  тесты: `TypicalShooter.LevelTiles.DoorTiles`, `ShaftTiles`, `ActorRolePrefabs`, `StyleRoles`, `NoStandIns`
- [x] 19. Роли `PuzzleTarget` / `PuzzleDestructible` / `PuzzleButton`, `PuzzleLamps`, `Mechanism`, `ShopOffer`, `Container`
  (вместо полей стилей и `ULevelGenSettings`) — тесты: `TypicalShooter.LevelTiles.PropTiles`, `StyleRoles`, `NoStandIns`,
  `ActorRolePrefabs`, `TypicalShooter.LevelRooms.RewardPoint`, `TypicalShooter.ArenaPuzzles.Flow`
- [x] 20. Прямота коридоров в стиле (R14) — тест: `TypicalShooter.LevelRooms.CorridorStraightness`
- [x] 21. Без ключей и контейнеров в коридорах (R15) — тесты: `TypicalShooter.LevelRooms.LockedDoors`, `LevelTiles.StyleRoles`
- [x] 22. Лифты-платформы удалены, переход — тайл `Elevator` (R16) — тесты: `TypicalShooter.LevelRooms.Build.Pieces`, `LevelTiles.StyleRoles`
- [x] 23. Ревард поинт с активацией, награда босса от тайла выхода (R17), роль `Container` удалена — тесты:
  `TypicalShooter.LevelRooms.RewardPoint`, `LevelTiles.StyleRoles`; с 2026-12-27 награду босса выдаёт его арена
- [x] 24. `ULevelSlotObject`: триггеры, лампы и механизм — не тайлы, а объекты слотов в своём списке набора (R18) — тесты:
  `TypicalShooter.LevelTiles.SlotObjects`, `LevelTiles.StyleRoles`
- [x] 25. Лампы и механизмы в слотах (R19) — тесты: `TypicalShooter.PuzzleSlots.Lamps`, `PuzzleSlots.Mechanisms`
- [x] 26. Ниши в скосах коридоров (R20) — тесты: `TypicalShooter.PuzzleSlots.ChamferNicheShape`, `PuzzleSlots.ChamferNiches`

Итерации 3–12 меняют классы ассетов. Пока commandlet-ы не перезапущены (итерация 15), часть ассетов теряет значения
удалённых полей. Каждая итерация перезапускает нужный commandlet, чтобы тесты оставались зелёными.

## Как устроено
- **Кто читает биом** (`ALevelRoomsBuilder`, на каждой машине из `FLevelBuildInfo`): `LevelRoomStyles::Pick` даёт стиль
  каждому блоку — арене запись из взвешенного списка её вида (большой — запись плана `FLevelBlock::StyleEntry`, малой —
  поток `Hash(сид, "LevelRoomArenaStyles")`), остальным — фиксированный стиль вида (коридор, лифт: вход / выходы /
  бонусные, магазин, наградная комната). Тайл куска — из набора стиля его блока (`GetPieceStyle`: стена между ареной и
  другим блоком — у арены, стены воздуха высокой арены — у неё), `LevelTiles::Pick` по роли и весам, сид = сид уровня + индекс куска.
- **Вид**: `FLevelPieceSpawner` ставит префаб, передаёт ему контекст (`FLevelTileContext`: роль, вариант места,
  соседи, сид), затем материал — оверрайд роли из стиля, иначе `ULevelTheme::ThemeMaterial`, и цвета темы в `Theme.*`
  (`ApplyLook`); лампы тайлов (`ULevelLampComponent`) получают точечный свет своего вида из `ULevelTheme::Lamps`
  (`LevelPieceSpawnerLamps.cpp`). `LightTint` — тон направленного света, `Sky` — материал небесной сферы вокруг уровня
  (`LevelRoomsBuilderSky.cpp`).
- **Двери, кабины** (R13) — тайлы ролей `Door` / `ElevatorCab`: `ALevelRoomsBuilder::PickActorTile` берёт
  префаб из набора стиля (класс обязан быть `LevelTiles::GetPrefabClass(роль)`). Дверь — из набора арены, если хоть одна
  сторона арена, иначе из набора `BlockA` (`GetDoorStyle`); лифт — из набора коридоров; кабина — из набора лифтов.
- **Головоломки, механизмы, магазин, контейнеры** (R13) — тоже тайлы через `PickActorTile`: триггеры — из набора блока
  головоломки (арена или коридор), механизм — блока, где стоит (что он берёт, строитель пишет в
  `FLevelMechanismSpot::Resource` на всех машинах: от этого зависит редкость наград), предложение — из набора магазина,
  контейнер — из набора комнаты, где лежит награда или ключ. Нет объекта триггера — головоломки нет, её награда закрыта.
- **Данные стилей**: виды разрушаемых триггеров (`DestructibleVariants`) и волны (`Encounter`) — стиль арены, босс — ярус
  биома, цены и состав магазина — стиль магазина (предмет — из `ShopLootTable` биома).
- **Высота** (R10a): строитель кладёт высоты стилей `BigArenaStyles` в `FLevelRoomsParams::BigArenaStyles`
  (`LevelRoomStyles::GetArenaOptions`), план выбирает запись и поднимает арену (подробно — [LevelRooms](LevelRooms.md),
  [LevelStructures](LevelStructures.md) R11, [LevelGenerationRules](LevelGenerationRules.md) A5).
- **Форма уровня** (R12): `StartRun` кладёт в `Rooms` строителя параметры профиля первого уровня, выходы несут параметры
  профиля следующего (`GetExitOptions`); клиентам они едут в `BuildInfo.Rooms`. Без забега — `LayoutProfile` строителя,
  без профиля — текущие `Rooms`. Контент: один `Run/DA_Layout_Default` на все 6 уровней; commandlet создаёт его только
  при отсутствии и сохраняет профили, выставленные уровням вручную. `LevelLayoutProfiles::Check` строит уровни на
  нескольких сидах со всеми высотами арен (`IsDataValid`, `-run=ValidateLevelTiles`).
- **Проверки**: `LevelTileValidation::CheckStyle` (набор есть, в нём тайл каждой роли, которую строят комнаты стиля),
  `CheckBiome`; `IsDataValid` у ассетов, `-run=ValidateLevelTiles`. Кусок роли без тайла пропускается с предупреждением.
- **Табличка выхода** показывает `Icon` биома назначения (`ALevelExit::GetBiomeIcon`).
- **Объекты слотов** (`LevelGen/Tiles/LevelSlotObject.h`): `ULevelSlotObject` {`Kind` (`ELevelSlotKind`: `Target`,
  `Destructible`, `Button`, `Mechanism`), `Prefab`}; набор держит их в `ULevelTileSet::SlotObjects` {объект, вес},
  `LevelSlotObjects::Pick / HasObject / CheckInWorld`. Строитель берёт их через `PickSlotObject`. Нужны наборам арен и
  коридоров (`CheckStyle`). Слот в префабе — `ULevelSlotComponent` (бывший `ULevelTriggerSlotComponent`). Ассеты `DA_Slot_*`.
- **Механизмы в слотах** (R19). Слоты есть в `BP_GreyRoom_Door` (механизм с каждой стороны) и на серых ядрах арен
  (места механизмов на полу). Механизм обхода: `PlaceDoorMechanisms` — слот двери со стороны
  игрока, нет слота — обход остаётся открытым (TileStates R31). Механизмы головоломки: общий план слотов (`PlanPuzzleSlots`, `ArenaPuzzleFit` может
  сменить вид или число), затем `PlacePuzzleMechanisms`; места — `MechanismPlaces`. В аренах без слотов улучшенная
  награда приходит после зачистки (TileStates R31).
- **Ниша скоса** (R20, `ALevelChamferNiche`, части — в блюпринтах, `DA_Tile_ChamferNiche` / `DA_Tile_Slums_ChamferNiche`): проём 160 см с полкой
  на 40 см, один слот на любой вид триггера и механизм. Размер проёма не зависит от растяжения скоса, глубина подходит и
  самому короткому. Над лестницей скос сплошной, слоты клеток лестниц не используются. Частоту ниш задаёт вес в наборе.
- **Награды** (`LevelGen/LevelReward.h`): `FLevelRewardSettings` (класс контейнера, уровень, редкость, сид),
  `LevelRewards::SpawnContainer`. Ревард поинт (`ULevelRewardPointComponent`: виртуальный `Activate` —
  один раз, событие `OnActivated`) стоит в префабе тайла `RewardPoint` или ядра; строитель находит точку награды
  (`GetRewardPoint`), арена активирует её (`ALevelArena::ActivateReward`). Нет точки — нет награды (предупреждение).
  Награду босса так же выдаёт его арена. Уровень лута вне забега —
  `ULevelGenSettings::DefaultLootLevel` (`ALevelRoomsBuilder::GetLootLevel`).
- Противники боя — ассет `ULevelEncounter` (`LevelGen/Rooms/LevelEncounter.h`): пул `FLevelEncounterEnemy`, число волн,
  кривая бюджета, максимум в волне. Стиль арены ссылается на него (`Encounter`), `LevelArenaWaves::Roll` бросает волны из
  него. Контент: `DA_Encounter_Security / _Ritual / _Hellfire` (`ApplyRunContent.cpp`), типы врагов добавляет
  `-run=ApplyEnemyContent`.

## Настройка контента
- Биом `DA_Biome_Test` (`/Game/Levels/Biomes/Common/Test/Common`; биомы забега — `/Game/Levels/Biomes/<Ярус>/<Биом>/Common`, см. [RunBiomes.md](RunBiomes.md), [ContentLayout](../ContentLayout.md)); темы `DA_Theme_*`, стили
  `DA_*Style_*`, наборы `DA_TileSet_*` — генерируются `-run=ApplyLevelGenContent` (`ApplyRunContent.cpp`, трущобы —
  `Private/LevelGen/Slums/`), руками не править: поменять код и перезапустить. Высоты арен: Security — высокая, Ritual —
  два слоя, Hellfire — один слой.
- Project Settings → Game → Level Generation → Rewards: класс наградного контейнера, уровень лута вне забега.
- `/Game/Levels/Encounters/Common/Common/Common/DA_Encounter_*`: противники стилей арен (генерируются, руками не править).

## Тесты
- `TypicalShooter.PuzzleSlots.Lamps` (головоломку показывает тайл награды или одна сторона двери; без ламп она всё равно
  есть), `PuzzleSlots.Mechanisms` (механизмы стоят в сдвинутых слотах двери / тайлов; без слотов нет ни их, ни дверей обхода), `LevelTiles.SlotObjects` (выбор по весу, класс префаба).
- `TypicalShooter.LevelRooms.RewardPoint` (точка ждёт, выдаёт один раз контейнер своего класса; награды арен — в точках тайлов),
  `TypicalShooter.Run.Build.LootLevelFromRun` (голый мир).
- `TypicalShooter.Run.Encounter.*` (без мира): броски волн из `ULevelEncounter`.
- Проверка 2026-12-15: сборка прошла; весь `TypicalShooter.LevelTiles.` — успешно после удаления фильтров `ULevelTile`.
- После сведения enum: сборка проходит, но профильный набор выявил 10 регрессий, связанных с общей ролью `Cover` и
  старыми префабами. Не считать миграцию ролей завершённой до появления контекста размещения/адаптивного актёра.
- Проверка 2026-12-15: сборка `TypicalShooterEditor Win64 Development` прошла; полный набор
  `TypicalShooter.+HarhalHexagonalGrid.` дал 667 успешных и 3 сбоя под `-NullRHI`.
- `TypicalShooter.HudStyle.Flow`, `TypicalShooter.Interaction.ListScroll` и `TypicalShooter.Interaction.ListWidget`
  проходят отдельно без `-NullRHI`; остальные регрессии из полного прогона исправлены и перепроверены.
- Проверка 2026-12-15 (структура данных S + T2b): сборка прошла, `-run=ApplyLevelGenContent` — 0 ошибок (16 серых тайлов,
  18 тайлов трущоб); полный прогон: 655 успешных, сбои только `-NullRHI`-тестов (проходят без него) и
  `Enemies.Coordination.Flow` (порядок тестов, отдельно проходит). Снимок редактора темы — `LevelTileEditor_Theme.png`.
  Без ниш убраны проверки «декор на аренах» (`LevelCores.Built`) и снимок `LevelRoomsFlow_Corridor.png`.

## Ограничения и грабли
- Три UI-теста из списка выше требуют обычного рендера: под `-NullRHI` Slate не получает нужную раскладку.

## Открытые задачи
- [ ] Реальные ассеты скайбокса (сейчас серые заготовки), свои иконки биомов (сейчас иконки предметов).
- [ ] Осветить закрытые части уровня (отложено 2027-01-01): код ламп (R4a) работает, но маркера нет ни в одном префабе, а
  `Lamps` пуст во всех темах. Клетки под другой клеткой тёмные: солнце и небо закрыты полом верхней. Материалы и Lumen ни при
  чём (проверено в редакторе на Трущобах и Литейной, Epic). Варианты по пробе:
  - лампы с тенями (рекомендуется), начать с 800 лм: маркер в `BP_GreyRoom_Floor` и двух полах Трущоб (наследуют ли его
    остальные полы, проверить), `Lamps` в темах и правка кода, чтобы лампа ставилась только под настоящим потолком
    (иначе их 85–89 на уровень вместо 22–26). GPU +0,5–0,7 мс (RTX 5070 Ti, 1080p). Без теней лампы светят сквозь стены;
  - слабая общая подсветка (Lumen Skylight Leaking 0,2): почти бесплатно, но плоско и холодно, первые секунды темно.
- [x] Убрать мёртвый код и ассеты (2026-12-15): `ALevelGreyStripe`, `ALevelGreyNiche`, `ALevelGreyProp`, `LevelCorridorDecor`
  (+ тест `LevelRooms.CorridorDecor`, `LevelTiles.KitPropWithoutBox`), незаполняемые `FreeArenaWalls` /
  `GetArenaWallCells` (проверка «ничего на рампе» в `TwoLayerArena.Built` теперь смотрит на триггеры головоломок),
  41 ассет-сирота: `BP_GreyDecor_*`, `BP_GreyNiche_*`, `BP_GreyRoom_Stripe` / `_DoorStripe`, `BP_GreyCorner_Pipe`,
  `BP_Slums_Decor_*` / `_Corner_*` / `_Niche_*` / `_Stripe` / `_DoorStripe`; осиротевшие doc-комментарии.
- [ ] Переименовать `ULevelArenaStyle` (пункт 3, отложено).
- [ ] Предупреждения Python при запуске редактора: флаг `bBaseColor` и поле `BaseColor` (и ещё пять пар в
  `FLevelThemeColors`, `ULevelTheme`, `FLevelSkySettings`) получают одно имя.

---
_Сверено с кодом: 2027-01-01 (лампы), 2026-12-30 (награды), 2026-12-27; имена тестов — 2026-12-31_
