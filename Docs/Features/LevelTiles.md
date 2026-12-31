# Заготовки тайлов уровня и их стили

**Статус:** 🟢 готово (ветка `feature/level-tiles`): окна редактора заготовки / набора / стиля; заготовки, наборы и стили в строителе, валидация (Data Validation и коммандлет), превью заготовки и стиля, мастерская `Lvl_TileWorkshop`, серый контент обоих биомов.

> **Генераторы удалены (2026-12-21, [RemoveGenerators.md](RemoveGenerators.md)).** Коммандлеты `-run=Apply*Content` /
> `ImportHudAssets` и их `.cpp`, упомянутые ниже, больше не существуют: ассеты, которые они создали, правятся руками в
> редакторе. Упоминания — история того, как ассеты появились.

> **2026-12-15:** данные биома переделаны ([BiomeSettings](BiomeSettings.md)): тема — ассет `ULevelTheme`, у каждой комнаты свой стиль
> (`ULevelRoomStyle`: набор тайлов, ядро, оверрайды материалов; у стиля арены ещё `ULevelEncounter`); тайлы — 21 роль без весов и
> фильтров, вес — у записи набора; окно стиля стало окном темы. Требования и план ниже — история фичи; «Как устроено»
> описывает текущий код.

## Что это
Инструмент для художника / дизайнера уровней: каждая часть геометрии комнат (пол, стена, проём, рампа, полоса
коридора, скос, перила, решётка, ниша) — отдельный ассет-заготовка с **ролью**, фильтрами и весом. Биом собирает
заготовки в набор, генератор берёт из набора подходящий вариант для каждого куска вместо единственного класса на роль.
**Стиль** — отдельный ассет с материалами и цветами по ролям (то, что сейчас `FLevelVisualTheme` внутри биома и стиля
арены). В редакторе заготовку видно на гекс-ячейке с габаритами, гранью, точкой origin и соседями; стиль — на тестовой
мини-раскладке; ошибки заготовок, наборов и стилей ловит валидация (в редакторе и коммандлетом).

## Требования
- R1. Ассет `ULevelTile`: роль `ELevelTileRole` (Floor, Ramp, Wall, Doorway, Stripe, DoorStripe, ChamferCorner, ChamferHalf, Railing,
  Grate, Niche), префаб (класс актора), вес, фильтры: типы комнат (`ELevelRoomKind`, пусто = любые) и высота в слоях
  (скосы: 1 / 2, 0 = любая).
- R2. Ассет `ULevelTileSet` — список заготовок. Подбор для куска (`LevelTiles::Pick`): только заготовки его роли, чьи
  фильтры подходят и вес > 0; заготовки с большим числом фильтров (тип комнаты, высота) важнее общих; среди равных —
  случайный по весу. Подбор
  детерминирован (зерно уровня + индекс куска): сервер и клиенты ставят одно и то же.
- R3. `FLevelRoomsBiome::TileSet`: если задан, строитель берёт куски (включая ниши коридоров) из него; роль без
  подходящей заготовки — старое поле биома (`Floor`, `Wall`, ...), затем серый класс по умолчанию. Биомы без набора
  строятся как раньше.
- R4. Стиль: материалы есть у каждой роли (сейчас только Floor / Wall / Doorway / Ramp / Stripe); ассет
  `ULevelTileStyle` хранит тему; биом и стиль арены могут ссылаться на него вместо встроенной темы (встроенная
  остаётся для совместимости). Смешение со стилем арены (`LevelVisualTheme::Blend`) работает как раньше.
- R5. Габариты роли (`LevelTileEnvelope`) из геометрии ячейки (`FLevelRoomGeometry`): пол — гекс ячейки и толщина,
  стена / проём / перила — грань × высота слоя, рампа — ячейка × слой, скос — длина его вида (угол / полускос) × слой, и т.д., с допуском.
- R6. Валидация заготовки: префаб задан и это актор; его габариты в пределах роли; у пола / рампы / решётки есть
  коллизия, блокирующая Pawn; фильтры имеют смысл для роли (высота — только скос; полосы — только коридоры). Набора:
  предупреждение о ролях без общей заготовки. Стиля: материал, которому задан цвет, не имеет параметра `Theme.*`.
  Сообщения видны в Data Validation редактора и в коммандлете `-run=ValidateLevelTiles` (код выхода ≠ 0 при ошибках).
- R7. Превью заготовки `ALevelTilePreview` (кладётся на карту-мастерскую): ставит префаб туда, куда его поставит
  строитель, и рисует ячейку, соседние ячейки, грань, origin со стрелкой +X, коробку габаритов роли (зелёная / красная по
  валидации); кнопки в Details: «Validate», «Next variant» (листает набор).
- R8. Превью стиля `ALevelStylePreview`: строит фиксированную мини-раскладку (комната, коридор с лестницей на второй
  слой, высокая комната с перилами, арена с проёмами) из выбранного набора и стиля тем же кодом, что строитель уровня;
  кнопка «Rebuild». Карта `Lvl_TileWorkshop` с обоими превью.
- R9. Серые заготовки биомов `DA_Biome_Test` / `DA_Biome_Foundry` переведены на наборы и стили через
  `-run=ApplyLevelGenContent`; уровни выглядят как раньше (`Run.Flow`, `LevelRooms.Flow` зелёные).
- R10. Редактор-окно ассетов (модуль `TypicalShooterEditor`, тип Editor): двойной клик по `ULevelTile` /
  `ULevelTileSet` / `ULevelTileStyle` в Content Browser открывает своё окно вместо общего редактора Data Asset — вкладки
  «Viewport» (своя превью-сцена, камера-орбита), «Details» (свойства ассета), «Issues» (ошибки / предупреждения
  валидации). Правка свойства сразу перестраивает сцену и список проблем; Save / Undo — как у любого ассета.
- R11. Окно заготовки: во вьюпорте — то же, что `ALevelTilePreview` (префаб на гекс-ячейке, соседи, грань, стрелка +X,
  габариты зелёные / красные); в тулбаре — тип комнаты и высота в слоях (контекст подбора). Кнопка «Create Prefab»:
  новый Blueprint-наследник рядом с ассетом (родитель — текущий префаб заготовки, иначе общая серая заготовка этой роли
  из шаблонного набора `ULevelGenSettings::TemplateTileSet`), сразу подставляется в `Prefab` и открывается.
- R12. Окно набора: список заготовок по ролям (роль, имя, вес, фильтры, значок ошибок); выбранная — во вьюпорте как в
  окне заготовки, «Next Variant» листает варианты её роли; «Issues» — проблемы набора (`CheckSet`) и выбранной заготовки.
- R13. Окно стиля: во вьюпорте мини-раскладка `LevelStylePreviewLayout` из шаблонного набора в этом стиле (как
  `ALevelStylePreview`), перестраивается при правке; «Issues» — `CheckStyle`.

**Вне рамок:** свой набор заготовок у стиля арены; целые ячейки по маске граней; редактирование меша внутри
инструмента (префаб собирается обычным Blueprint-редактором); двери, лифты, укрытия, механизмы — у них свои классы
в биоме.

**Открытые вопросы:**
- Нужен ли фильтр «стена наружу / между блоками»?
- Перезаписывать ли ручные правки серых ассетов / мастерской при `-run=ApplyLevelGenContent` (сейчас — да).

## План итераций
- [x] 1. `ELevelTileRole`, `ULevelTile`, `LevelTiles::Matches` (роль куска + фильтры) — тест `TypicalShooter.LevelTiles.Matches*` (удалены 2026-12-24)
- [x] 2. `ULevelTileSet`, `LevelTiles::Pick` (специфичные важнее, веса, детерминизм, пусто) — тест `LevelTiles.Pick*`
- [x] 3. Рефакторинг: выбор префаба куска строителя вынесен в `LevelRoomPiecePrefabs::GetBiomePrefab` (без изменения поведения) — тест `LevelTiles.BiomePrefab`, `LevelRooms.*` зелёные
- [x] 4. Строитель берёт куски и ниши из `TileSet` с откатом на старые поля — тесты `LevelTiles.BuiltFromSet`, `BuiltSameTiles` (голый мир)
- [x] 5. Тема: материалы для всех ролей — тесты `LevelTiles.ThemeMaterialPerRole`, `ThemeMaterialFallback`, `ThemeBlendRoles` (удалены 2026-12-15)
- [x] 6. `ULevelTileStyle`, ссылки из биома и стиля арены — тесты `LevelTiles.StyleOverridesInline`, `StyleBuilt` (удалены 2026-12-15)
- [x] 7. `LevelTileEnvelope` + чистая проверка `LevelTileValidation::Check` — тесты `LevelTiles.Envelope*`, `Validate*`
- [x] 8a. Замер префаба в мире (`LevelTileMeasure`), проверка заготовки в мире, `ULevelTile::IsDataValid` — тесты `LevelTiles.MeasurePrefab`, `CheckInWorld`, `DataValidation`
- [x] 8b. Проверки набора (роли без общей заготовки, пустые ссылки) и стиля (материал без параметров `Theme.*`), их `IsDataValid` — тесты `LevelTiles.CheckSet`, `CheckTheme`
- [x] 9. Коммандлет `-run=ValidateLevelTiles` — ручная проверка (запуск на контенте, код выхода)
- [x] 10. Рефакторинг: спавн кусков и тема вынесены из строителя в `FLevelPieceSpawner` — тесты `LevelRooms.*` / `Run.*` зелёные
- [x] 11. `ALevelTilePreview` — тесты `LevelTiles.TilePreview`, `TilePreviewVariants` (голый мир: префаб в трансформе куска, линии ячейки / грани)
- [x] 12. `ALevelStylePreview` + мини-раскладка — тесты `LevelTiles.StylePreviewLayout` (все роли, кроме ниши), `StylePreview`
- [x] 13. Контент: заготовки, наборы и стили для двух биомов, карта `Lvl_TileWorkshop` — ручная проверка + `Run.Flow` / `LevelRooms.Flow`
- [x] 14. Документ, CLAUDE.md, скриншот мастерской — тест `LevelTiles.WorkshopFlow`
- [x] 15. Модуль `TypicalShooterEditor` (Editor, зависит от игрового модуля), пустой — тест `TypicalShooter.LevelTileEditor.ModuleLoaded`
- [x] 16. `FLevelTileEditorScene`: превью-сцена с `ALevelTilePreview` / `ALevelStylePreview` + сбор проблем — тесты `LevelTileEditor.TileScene`, `ThemeScene` (без окна)
- [x] 17. Окно заготовки: тулкит (Viewport / Details / Issues), регистрация через `UAssetDefinition`, перестройка при правке — тест `LevelTileEditor.TileEditorOpens` (удалён 2026-12-24; открыть ассет, вкладки, сцена, правка → проблемы)
- [x] 18. Тулбар заготовки (тип комнаты, слои) + «Create Prefab», `ULevelGenSettings::TemplateTileSet` — тест `LevelTileEditor.CreatePrefab` (удалён 2026-12-24)
- [x] 19. Окно набора: список по ролям, выбор → вьюпорт, Next Variant, проблемы набора — тест `LevelTileEditor.SetEditor`
- [x] 20. Окно стиля: мини-раскладка в стиле, перестройка при правке, проблемы стиля — тест `LevelTileEditor.ThemeEditor`
- [x] 21. Документ, CLAUDE.md, скриншоты окон (рендер-редактор) — тест `LevelTileEditor.Screenshots`

## Как устроено
- Тайл — блюпринт-наследник `ALevelTileActor` ([LevelTileActor.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileActor.h),
  [TileActor](TileActor.md)): роль `TileRole` (`ELevelTileRole`: `Floor`, `Wall`, `Cover`, `Pillar`, `ChamferCorner`,
  `ChamferHalf`, `Core`, `Structure`, `SpawnPoint`, `RewardPoint`, `Elevator`, `Exit`, `Door`, `ElevatorCab`, `Shop`) — свойство класса; у
  ролей с поведением класс обязан быть своего рода (`LevelTiles::GetPrefabClass`). Веса и фильтров у тайла нет. Данные ядра и
  структуры — тоже свойства класса: `ALevelCoreTileActor` (клетки с ролями `Cells`, `bAllowsDoorCells`) и
  `ALevelStructureTileActor` (клетки, части), [CoreEditor](CoreEditor.md); ядра комнаты — записи `Core` набора её стиля, у магазина — `Shop` (тоже `ALevelCoreTileActor`, +X — его спина, к глухой стене).
- `ULevelTileSet` ([LevelTileSet.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileSet.h)): `Roles` — группы
  `FLevelTileSetRole` {роль, записи `FLevelTileSetEntry` {`TileClass` — мягкая ссылка на класс, вес}}; `LoadTile` — данные тайла (CDO класса); `AddTile`, `FindRole`, `GetTiles`; `SlotObjects` — объекты слотов (триггеры, механизм: `ULevelSlotObject`, не тайлы, BiomeSettings R18);
  `FLevelTileSetRole::GetChance(i)` = вес / сумма годных весов роли (столбец Chance в окне набора).
- `LevelTiles` ([LevelTiles.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTiles.h)): `GetRole(кусок)` (рампа →
  `Elevator`, перила → `Wall`, решётка → `Floor`), `GetVariant(кусок)` (`ELevelTileVariant`: перила — `Overlook`,
  решётка — `Grate`, иначе `Default`), `Pick(набор, запрос, сид)` — запись роли по весу (вес > 0) из `FRandomStream` от
  зерна, никого — пусто; классы при этом не загружаются; `MakePieceSeed(сид уровня, индекс куска)` — одинаково на сервере и клиентах.
  `LevelRoomPiecePrefabs::GetPrefab(набор, кусок, сид)` — префаб выбранного тайла; нет тайла — пусто,
  кусок не ставится.
- `ALevelTileActor` в окне своего блюпринта показан с линиями роли и проблемами ([TileActor](TileActor.md)); при сборке `SetTileContext(FLevelTileContext)` — роль,
  вариант места, соседи, номер уровня, сид, материал темы, цвета, оверрайд стиля; актёр отвечает в `HandleTileContext`
  (C++: серые стена / пол перестраиваются в перила / решётку) и `OnTileContextApplied` (BP).
- Спавн кусков `FLevelPieceSpawner` ([LevelPieceSpawner.h](../../Source/TypicalShooter/Public/LevelGen/Rooms/LevelPieceSpawner.h)):
  набор и стиль куска — от колбэка `GetStyle` (строитель: стиль блока), сначала контекст, затем вид (`ApplyLook`:
  материал — оверрайд роли из стиля, иначе `ThemeMaterial` темы; цвета `Theme.*` динамическим инстансом; тег
  `LevelTheme.Keep` сохраняет свой материал), затем лампы (`ApplyLamps`). Роль без тайла в наборе — кусок пропускается,
  предупреждение в лог один раз на роль. Строитель и оба превью используют его.
- Превью заготовки `ALevelTilePreview` ([LevelTilePreview.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTilePreview.h),
  editor-only актор): кусок роли в ячейке (0, 0) слоя 0 (`LevelTilePreviewPiece::Make`) ставится `UChildActorComponent`
  туда, куда его поставит строитель (`FLevelPieceSpawner::GetPieceTransform`). Линии: гекс ячейки, соседи, грань или
  скос со стойками, стрелка +X origin, коробка габаритов роли (зелёная / красная при ошибках). Проверка —
  `LevelTileValidation::Check` с замером показанного актора, список — `Issues`. Кнопки **Validate**, **Next Variant**
  (следующий тайл той же роли из `Set`).
- Превью темы `ALevelStylePreview` ([LevelStylePreview.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelStylePreview.h),
  editor-only актор): мини-раскладка `LevelStylePreviewLayout::Make` (комнаты, двери, перила и решётки — Project Settings → Level Tile Preview) через `FLevelPieceSpawner`; куски — из `TileSet` (иначе набора стиля биома), вид — `Theme` (иначе
  тема биома), `Seed` выбирает варианты. Куски транзиентные, перестройка в `OnConstruction` и кнопкой **Rebuild**.
- Габариты роли `LevelTileEnvelope::Get(роль, геометрия)` ([LevelTileEnvelope.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileEnvelope.h)) —
  коробка в собственных координатах префаба, запас — доля тайла `Spare Share` (Level Generation): пол — гекс ± полслоя; `Elevator` (рампа) —
  ячейка, слой вверх; стена / дверь — грань, слой; скос — длина вида (+ стыки) по Y, один слой; укрытие — грань; колонна — угол;
  точки появления / награды — пол клетки до слоя; объект слота — по четверти тайла вокруг слота (`LevelSlotObjects::CheckInWorld`); `Exit`, `ElevatorCab` — клетка от −полслоя до слоя; `Door` — грань; ядро — по своим клеткам (`GetCore`).
- `LevelTileValidation` ([LevelTileValidation.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileValidation.h)):
  `Check(тайл, замер?, геометрия)` — класс не для этой роли; с замером: нет геометрии, геометрия вне габаритов, верх пола не на
  Z = 0, пол / рампа не блокирует Pawn, слоты и точки ядра; `CheckSet` — пустые записи, класс не загрузился, роль тайла не та, что у группы; `CheckTheme` — материал темы без
  параметров `Theme.*`; `CheckStyle` — нет набора, нет тайла роли, которую строят комнаты стиля (пол, стена, дверь, скос,
  `Elevator`; `Door`; у лифтов `ElevatorCab`, у арен укрытие, колонна, точка появления,
  у арен и коридоров объекты слотов всех видов, у магазина `ShopOffer` и тайл `Shop` со слотом на каждый товар, у арен и комнат наград `RewardPoint`); `CheckBiome` — стили биома, `Exit` только у лифта. `IsDataValid` тайла (замер в
  `FPreviewScene`), набора, темы, стиля, биома отдают это в Data Validation.
- Замер `LevelTileMeasure::Measure(world, prefab)`: префаб в начале координат без масштаба, границы зарегистрированных
  примитивов (кроме editor-only), `bBlocksPawn`, слоты триггеров, точки; актор сразу удаляется.
- Коммандлет `UValidateLevelTilesCommandlet`: все тайлы / наборы / темы / стили / биомы из Asset Registry, каждая
  проблема — в `LogTypicalShooter`, итог «N assets, E errors, W warnings», код выхода 1 при ошибках.
- Тексты, раскладки, колонки списка, камера и рисование клеток в окнах — Project Settings → Game → Level Tile Editor
  (`ULevelTileEditorSettings`), отступы и значки — Editor Look. Имя вкладки — имя значения `ELevelTileEditorTab`; меняя вкладки, смени
  и `Layout` окна в настройках, иначе редактор откроет старую сохранённую раскладку.
- Окна редактора — модуль `TypicalShooterEditor` (зависит от игрового, не наоборот):
  - `FLevelTileEditorScene` — `FPreviewScene` окон: `ShowTile(класс, набор, вид комнаты, слои, поворот ядра)` (`ALevelTilePreview`),
    `ShowTheme(тема, набор, биом)` (`ALevelStylePreview`); `GetIssues()`, `GetBounds()`.
  - `FLevelTileEditorToolkit` — общая часть: вкладки Viewport, Details, Issues; перестройка на `OnObjectPropertyChanged`
    и Undo / Redo.
  - `FLevelTileSetAssetEditor` (`UAssetDefinition_LevelTileSet`): список тайлов по ролям с весом и шансом, выбранный —
    во вьюпорте, **Next Variant**, Issues = `CheckSet` + выбранный тайл.
  - `FLevelThemeAssetEditor` (`UAssetDefinition_LevelTheme`): мини-раскладка шаблонного набора в этой теме,
    Issues = `CheckTheme`.

## Настройка контента
- Окна редактора: двойной клик по набору / теме в Content Browser (что видно — см. выше); двойной клик по тайлу в списке
  набора открывает его блюпринт с тем же превью, вкладками Issues и Cells.
- Новый тайл — блюпринт-наследник похожего тайла (или `LevelTileActor` / `LevelCoreTileActor` / `LevelStructureTileActor`),
  `Role` в Class Defaults, затем запись в группе этой роли набора (Data Asset → `LevelTileSet`). Набор указывается в стиле комнаты (`TileSet`),
  стили — в биоме ([BiomeSettings](BiomeSettings.md)). Шаблонный набор: Project Settings → Game → Level Generation →
  Tiles → `Template Tile Set`.
- Проверка: Data Validation при сохранении или ПКМ → Asset Actions → Validate; весь контент без редактора —
  `UnrealEditor-Cmd.exe <uproject> -run=ValidateLevelTiles -unattended -nopause -NullRHI`.
- Серый контент лежит в `/Game/Levels/<Тип>/Common/Common/<Common|Вид_Стиль>` ([ContentLayout](../ContentLayout.md)) и правится руками:
  набор `DA_TileSet_GreyRooms` и наборы стилей (`DA_TileSet_ArenaStyle_*`, `_CorridorStyle_Grey`,
  `_Elevator` …, ядра — только свои); тайлы `BP_GreyRoom_*` собраны из компонентов ([NoConstantsInCode](NoConstantsInCode.md)).
- Мастерская `/Game/Levels/Maps/Common/Common/Common/Lvl_TileWorkshop`: превью темы обоих биомов и ряд
  превью тайлов набора (`StylePreview_*` / `TilePreview_*` в Outliner). Свой тайл: перетащить
  `LevelTilePreview` на карту, указать класс в `Tile` (и `Set`).

## Тесты
- `TypicalShooter.LevelTiles.FloorMaterials` — материалам на инстансах пола разрешено Instanced Static Meshes: без флага
  в редакторе всё выглядит верно, а в собранной игре пол получает стандартный материал.
- `StandableIsNoMovingBase` — всё, на чём стоит пешка (полы, скосы, ядра), не `Movable`; `PreviewHoldsStillPrefab` —
  превью тайла держит такой префаб и переставляет его без отказов движка; `StylePreviewWithoutSetIsQuiet`.
- Чистая логика: `TypicalShooter.LevelTiles.RoleOfPiece`, `PickNone`, `PickWeighted`, `PickDeterministic`,
  `SetChance` (шансы записей); `PickFilteredFirst` / `ValidateFilters` — что
  старых фильтров больше нет (подбор только по роли).
- Сборка (голый мир): `BuiltFromSet` (стены / перила из тайла `Wall`, полы / решётки из `Floor`), `BuiltSameTiles`,
  `BiomePrefab` (серые классы без набора), `PrefabVariants` (стена / пол показывают части нужного вида),
  `TileContext`, `ExitTileBuilt`, `ThemeKeepsTagged`.
- Проверки: `EnvelopeFloor`, `EnvelopeFaces`, `EnvelopeDecorPillar`, `ExitEnvelope`, `ValidateGood`, `ValidatePrefab`, `SetRoleMismatch` (тайл чужой роли в группе),
  `ValidateGeometry`, `ValidateSlots`, `ValidateExit`, `CoreValidation`, `MeasurePrefab`, `CheckInWorld`, `DataValidation`,
  `CheckSet`, `CheckTheme`, `StyleRoles` (стиль без тайла роли — ошибка), `BiomeExitTiles`, `BiomeRewardCores`.
- Превью: `TilePreview`, `TilePreviewVariants`, `StylePreviewLayout`, `StylePreview`; `WorkshopFlow`
  (редактор, без PIE) — мастерские без проблем; в рендерящем редакторе `LevelTilesWorkshop_Style.png` / `_Tiles.png`.
- Окна: `TypicalShooter.LevelTileEditor.ModuleLoaded`, `TileScene`, `ThemeScene`,
  `SetEditor`, `ThemeEditor`, `StableExposure`, `Screenshots` (`LevelTileEditor_Tile.png` / `_Set.png` /
  `_Style.png`).
- Контент (2026-12-15): `ApplyLevelGenContent` — 0 ошибок; `ValidateLevelTiles` — 67 ассетов, 0 ошибок, 0
  предупреждений; `Run.Flow`, `LevelRooms.Flow`, `LevelStructures.Flow`, `ArenaPuzzles.Flow`, `WorkshopFlow`,
  `LevelTileEditor.Screenshots` зелёные в рендерящем редакторе.

## Ограничения и грабли
- Всё, на чём стоит пешка, — `Static` (и корень префаба тоже: статичная часть не крепится к подвижному родителю). Тайлы
  спавнятся на каждой машине сами и не реплицируются: подвижный пол клиент шлёт серверу как движущуюся опору, тот не
  может её найти и отбрасывает поправки позиции. Подвижные части префаба (не под пешкой) могут оставаться `Movable`.
  Освещение в проекте только динамическое (`r.AllowStaticLighting=False`).
- Превью — editor-only акторы: в PIE их нет; смотреть мастерскую в редакторе.
- Окна перестраиваются по `OnObjectPropertyChanged` ассета (или заготовки набора) и Undo / Redo; перекомпиляция
  префаба сама окно не обновляет — тронуть любое поле или переоткрыть.
- Вьюпорт окон — с фиксированной экспозицией (`FixedEV100 = 0`): автоэкспозиция в маленькой превью-сцене не
  устаканивается, кадры прыгали между тёмным и светлым (мерцание при вращении).
- Тест окна, открывающий ассет, — только на ассете в пакете (`/Temp/...`, `RF_Public | RF_Standalone`): редактор
  ассетов не открывает транзиентные объекты.
- Куски превью стиля транзиентные: не сохраняются, после загрузки карты строятся заново в `OnConstruction`.
- Сцен-капчер в карте без запечённого неба тёмный — скриншоты мастерской сняты без освещения.

## Открытые задачи
- [ ] Фильтр «стена наружу / между блоками» (открытый вопрос).
- [x] Свои наборы заготовок у стилей арен — сделано в [BiomeSettings](BiomeSettings.md).
- [ ] Подписи заготовок прямо над превью в мастерской (сейчас — имена в Outliner).

---
_Сверено с кодом: 2026-12-24; имена тестов — 2026-12-31_
