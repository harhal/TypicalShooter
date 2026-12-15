# Заготовки тайлов уровня и их стили

**Статус:** 🟢 готово (ветка `feature/level-tiles`): окна редактора заготовки / набора / стиля; заготовки, наборы и стили в строителе, валидация (Data Validation и коммандлет), превью заготовки и стиля, мастерская `Lvl_TileWorkshop`, серый контент обоих биомов.

> **2026-12-15:** данные биома переделаны ([BiomeSettings](BiomeSettings.md)): тема — ассет `ULevelTheme`, у каждой комнаты свой стиль
> (`ULevelRoomStyle`: набор тайлов, ядро, оверрайды материалов, `ULevelEncounter`). Упоминания `FLevelVisualTheme`,
> `ULevelTileStyle`, запасных префабов и `ArenaWavePool` ниже описывают старую структуру.

## Что это
Инструмент для художника / дизайнера уровней: каждая часть геометрии комнат (пол, стена, проём, рампа, полоса
коридора, скос, перила, решётка, ниша) — отдельный ассет-заготовка с **ролью**, фильтрами и весом. Биом собирает
заготовки в набор, генератор берёт из набора подходящий вариант для каждого куска вместо единственного класса на роль.
**Стиль** — отдельный ассет с материалами и цветами по ролям (то, что сейчас `FLevelVisualTheme` внутри биома и стиля
арены). В редакторе заготовку видно на гекс-ячейке с габаритами, гранью, точкой origin и соседями; стиль — на тестовой
мини-раскладке; ошибки заготовок, наборов и стилей ловит валидация (в редакторе и коммандлетом).

## Требования
- R1. Ассет `ULevelTile`: роль `ELevelTileRole` (Floor, Ramp, Wall, Doorway, Stripe, DoorStripe, Chamfer, Railing,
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
  стена / проём / перила — грань × высота слоя, рампа — ячейка × слой, скос — 100 см × слой(и), и т.д., с допуском.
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
- [x] 1. `ELevelTileRole`, `ULevelTile`, `LevelTiles::Matches` (роль куска + фильтры) — тест `TypicalShooter.LevelTiles.Matches*`
- [x] 2. `ULevelTileSet`, `LevelTiles::Pick` (специфичные важнее, веса, детерминизм, пусто) — тест `LevelTiles.Pick*`
- [x] 3. Рефакторинг: выбор префаба куска строителя вынесен в `LevelRoomPiecePrefabs::GetBiomePrefab` (без изменения поведения) — тест `LevelTiles.BiomePrefab`, `LevelRooms.*` зелёные
- [x] 4. Строитель берёт куски и ниши из `TileSet` с откатом на старые поля — тесты `LevelTiles.BuiltFromSet`, `BuiltSameTiles` (голый мир)
- [x] 5. Тема: материалы для всех ролей — тесты `LevelTiles.ThemeMaterialPerRole`, `ThemeMaterialFallback`, `ThemeBlendRoles`
- [x] 6. `ULevelTileStyle`, ссылки из биома и стиля арены — тесты `LevelTiles.StyleOverridesInline`, `StyleBuilt`
- [x] 7. `LevelTileEnvelope` + чистая проверка `LevelTileValidation::Check` — тесты `LevelTiles.Envelope*`, `Validate*`
- [x] 8a. Замер префаба в мире (`LevelTileMeasure`), проверка заготовки в мире, `ULevelTile::IsDataValid` — тесты `LevelTiles.MeasurePrefab`, `CheckInWorld`, `DataValidation`
- [x] 8b. Проверки набора (роли без общей заготовки, пустые ссылки) и стиля (материал без параметров `Theme.*`), их `IsDataValid` — тесты `LevelTiles.CheckSet`, `CheckStyle`
- [x] 9. Коммандлет `-run=ValidateLevelTiles` — ручная проверка (запуск на контенте, код выхода)
- [x] 10. Рефакторинг: спавн кусков и тема вынесены из строителя в `FLevelPieceSpawner` — тесты `LevelRooms.*` / `Run.*` зелёные
- [x] 11. `ALevelTilePreview` — тесты `LevelTiles.TilePreview`, `TilePreviewVariants` (голый мир: префаб в трансформе куска, линии ячейки / грани)
- [x] 12. `ALevelStylePreview` + мини-раскладка — тесты `LevelTiles.StylePreviewLayout` (все роли, кроме ниши), `StylePreview`
- [x] 13. Контент: заготовки, наборы и стили для двух биомов, карта `Lvl_TileWorkshop` — ручная проверка + `Run.Flow` / `LevelRooms.Flow`
- [x] 14. Документ, CLAUDE.md, скриншот мастерской — тест `LevelTiles.WorkshopFlow`
- [x] 15. Модуль `TypicalShooterEditor` (Editor, зависит от игрового модуля), пустой — тест `TypicalShooter.LevelTileEditor.ModuleLoaded`
- [x] 16. `FLevelTileEditorScene`: превью-сцена с `ALevelTilePreview` / `ALevelStylePreview` + сбор проблем — тесты `LevelTileEditor.TileScene`, `StyleScene` (без окна)
- [x] 17. Окно заготовки: тулкит (Viewport / Details / Issues), регистрация через `UAssetDefinition`, перестройка при правке — тест `LevelTileEditor.TileEditorOpens` (открыть ассет, вкладки, сцена, правка → проблемы)
- [x] 18. Тулбар заготовки (тип комнаты, слои) + «Create Prefab», `ULevelGenSettings::TemplateTileSet` — тест `LevelTileEditor.CreatePrefab`
- [x] 19. Окно набора: список по ролям, выбор → вьюпорт, Next Variant, проблемы набора — тест `LevelTileEditor.SetEditor`
- [x] 20. Окно стиля: мини-раскладка в стиле, перестройка при правке, проблемы стиля — тест `LevelTileEditor.StyleEditor`
- [x] 21. Документ, CLAUDE.md, скриншоты окон (рендер-редактор) — тест `LevelTileEditor.Screenshots`

## Как устроено
- `ULevelTile` ([LevelTile.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTile.h)): роль `ELevelTileRole`,
  префаб, вес, фильтры `RoomKinds` / `Layers`.
- `LevelTiles` ([LevelTiles.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTiles.h)): `GetRole(piece)`
  (полоса с `Door` = `DoorStripe`), `MakeQuery(piece)` → `FLevelTileQuery` {роль, тип комнаты, высота},
  `Matches(tile, query)`. Ниши кусками не являются — их запрос строится отдельно (роль `Niche`, коридор).
- `ULevelTileSet` ([LevelTileSet.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileSet.h)) — список
  заготовок. `LevelTiles::Pick(set, query, seed)`: подходящие с весом > 0, из них только с наибольшим числом фильтров,
  одна по весу из `FRandomStream` от CRC зерна (соседние зёрна не дают соседних чисел); никого — `nullptr`.
- `LevelRoomPiecePrefabs::GetBiomePrefab` ([LevelRoomPiecePrefabs.h](../../Source/TypicalShooter/Public/LevelGen/Rooms/LevelRoomPiecePrefabs.h)):
  поле биома для куска (пол по типу комнаты, полоса у двери; перила / решётка — серые классы по умолчанию).
  `GetPrefab(set, piece, seed)` — заготовка из `FLevelRoomsBiome::TileSet`, иначе `GetBiomePrefab`. Зерно куска
  `LevelTiles::MakePieceSeed(Layout.Seed, индекс куска в LevelRoomPieces::Collect)` — одинаково на сервере и клиентах.
- Ниши: `CountNichePrefabs` = длина `CorridorWallDecor`, но не меньше 1, если в наборе есть ниши (иначе слоты не
  разыгрываются); `GetNichePrefab` — заготовка-ниша (запрос по куску-скосу), иначе `CorridorWallDecor[индекс]`. Части
  скоса вокруг ниши — та же заготовка скоса, что у целого куска.
- Тема (`FLevelVisualTheme`): материал на каждую роль, `GetMaterial(ELevelTileRole)`. Новые поля откатываются на старые:
  `DoorStripe` → `Stripe`, `Chamfer` / `Railing` → `Wall`, `Grate` → `Floor`; `Niche` без материала оставляет нише
  свой (как раньше, только цвета). `Blend` переносит и новые поля. Тема применяется по роли куска
  (`FLevelPieceSpawner::ApplyTheme(actor, role, theme)`).
- Спавн кусков `FLevelPieceSpawner` ([LevelPieceSpawner.h](../../Source/TypicalShooter/Public/LevelGen/Rooms/LevelPieceSpawner.h)):
  мир + часть биома `Rooms` + геометрия; `SpawnAll(pieces, seed)` — каждый кусок заготовкой из набора / полем биома
  на его месте (`GetPieceTransform`), скосы с нишей — раздельно (`LevelPieceSpawnerNiches.cpp`), тема куска — от
  колбэка `GetTheme`; владелец и тег задаются снаружи. `ALevelRoomsBuilder` отдаёт ему раскладку и свою тему кусков
  (биом + стиль арены); превью заготовки и стиля используют его же.
- Превью заготовки `ALevelTilePreview` ([LevelTilePreview.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTilePreview.h),
  editor-only актор): кусок роли в ячейке (0, 0) слоя 0 (`LevelTilePreviewPiece::Make`: грани — вправо, скос / ниша —
  прямого коридора, высота скоса `LayerCount`) ставится `UChildActorComponent` туда, куда его поставит строитель
  (`FLevelPieceSpawner::GetPieceTransform` / `GetNicheTransform`, относительно превью); серой нише — размер по умолчанию
  биома. Линии (`ULineBatchComponent`, только в редакторе): гекс ячейки (светлый), соседей (серые), грань или скос куска
  со стойками на высоту слоя (жёлтые), стрелка +X из origin префаба (оранжевая), коробка габаритов роли — зелёная, красная
  при ошибках. Проверка — `LevelTileValidation::Check` с замером показанного актора (`LevelTileMeasure::MeasureActor` в
  его собственных координатах), список — `Issues`. Перестраивается в `OnConstruction` (смена свойств, перемещение);
  кнопки Details: **Validate** (ещё и в лог), **Next Variant** (следующая заготовка той же роли из `Set`, без заготовки —
  первая).
- Превью стиля `ALevelStylePreview` ([LevelStylePreview.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelStylePreview.h),
  editor-only актор): строит мини-раскладку `LevelStylePreviewLayout::Make` (комната из двух ячеек → дверь → коридор с
  лестницей на второй слой → верхний коридор с перилами над высокой комнатой; коридор → дверь арены → арена из четырёх
  ячеек, одна — решётка) через `FLevelPieceSpawner` — тот же код, что у строителя уровня. Куски — из `TileSet`
  (иначе набора биома), недостающие — из полей `Biome` (без биома — только набор); тема всех кусков — `Style` (иначе
  биома); `Seed` выбирает варианты и ниши. Спавнер ставит куски относительно превью (`Origin`) и транзиентными
  (`bTransient`: не сохраняются с картой, могут появляться из construction script). Перестраивается в `OnConstruction`
  и кнопкой **Rebuild**; при удалении превью куски удаляются.
- Стиль `ULevelTileStyle` ([LevelTileStyle.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileStyle.h)) — ассет
  с одной `FLevelVisualTheme`. `ULevelBiome::Style` / `ULevelArenaStyle::TileStyle` заменяют встроенную `Theme`;
  строитель читает тему только через `GetTheme()` (куски, декор арен, триггеры головоломок, свет).
- Габариты роли `LevelTileEnvelope::Get(role, geometry)` ([LevelTileEnvelope.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileEnvelope.h)) —
  коробка в собственных координатах префаба (как его ставит строитель), запас — десятая часть тайла:
  пол / решётка — гекс ячейки ± полслоя; рампа — ячейка, слой вверх; стена / проём / перила — грань, слой, толщина до
  четверти тайла; полоса — от центра до грани, плоская; скос — 100 см (+40 на стыки) по Y, слой; ниша — за щелью (−X), слой.
- `LevelTileValidation::Check(tile, measure?, geometry)` ([LevelTileValidation.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileValidation.h)):
  ошибки — нет префаба, нет геометрии, геометрия вне габаритов (подсказка: pivot / масштаб), верх пола / решётки не на
  Z = 0 (±5 см), пол / рампа / решётка не блокирует Pawn; предупреждения — вес 0, `Layers` не у скоса, коридорная роль
  с `RoomKinds` без коридора. Без замера (`measure` = null) проверяются только префаб и фильтры.
- Замер `LevelTileMeasure::Measure(world, prefab)` ([LevelTileMeasure.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/LevelTileMeasure.h)):
  префаб ставится в начало координат мира без масштаба, границы = сумма границ зарегистрированных примитивов (кроме
  editor-only), `bBlocksPawn` = хоть один блокирует `ECC_Pawn`; актор сразу удаляется. `CheckInWorld` грузит префаб,
  меряет и вызывает `Check`. `ULevelTile::IsDataValid` делает это в `FPreviewScene` (мир редактора не трогается):
  ошибки — в Data Validation как ошибки, предупреждения — как предупреждения.
- Набор и стиль ([LevelTileSetValidation.cpp](../../Source/TypicalShooter/Private/LevelGen/Tiles/LevelTileSetValidation.cpp)):
  `CheckSet` — предупреждения о пустых записях и о ролях, которые нужны строителю (пол, рампа, стена, проём, полоса,
  полоса у двери, скос), без общей заготовки (без фильтров, вес > 0) — такие куски возьмутся из полей биома; перила,
  решётка и ниша не требуются. `CheckStyle` — если стиль задаёт цвет, каждый его материал должен иметь параметр
  `Theme.Base` / `Theme.Accent` / `Theme.Emissive` (иначе цвет до него не дойдёт). `IsDataValid` у обоих — только
  предупреждения, ассеты остаются валидными.
- Коммандлет `UValidateLevelTilesCommandlet` ([ValidateLevelTilesCommandlet.h](../../Source/TypicalShooter/Public/LevelGen/Tiles/ValidateLevelTilesCommandlet.h)):
  находит через Asset Registry все `ULevelTile` / `ULevelTileSet` / `ULevelTileStyle`, заготовки меряет в
  `FPreviewScene`, каждую проблему пишет в `LogTypicalShooter` (Warning / Error) с путём ассета, в конце — итог;
  код выхода 1, если есть ошибки.
- Окна редактора живут в модуле `TypicalShooterEditor` (`Source/TypicalShooterEditor`, тип Editor, в `.uproject` и
  `TypicalShooterEditor.Target.cs`; зависит от игрового модуля, не наоборот).
- `FLevelTileEditorScene` ([LevelTileEditorScene.h](../../Source/TypicalShooterEditor/Public/LevelTileEditor/LevelTileEditorScene.h)) —
  `FPreviewScene` окон: `ShowTile(Tile, Set, RoomKind, Layers)` ставит в свой мир транзиентный `ALevelTilePreview`
  (переиспользуется), `ShowStyle(Style, Set, Biome)` — `ALevelStylePreview`; одно убирает другое. `GetIssues()` —
  проблемы с важностью (у заготовки — `ALevelTilePreview::GetIssueList`, замер в мире сцены; у стиля — `CheckStyle`),
  `GetBounds()` — что кадрировать камере.
- `FLevelTileEditorToolkit` ([LevelTileEditorToolkit.h](../../Source/TypicalShooterEditor/Public/LevelTileEditor/LevelTileEditorToolkit.h)) —
  общая часть окон (`FAssetEditorToolkit`): вкладки Viewport (`SLevelTileEditorViewport` — `SEditorViewport` на сцене,
  камера кадрирует `GetBounds()` при открытии), Details (`IDetailsView` ассета), Issues (`SLevelTileIssueList`, ошибки
  первыми, «No issues»). Перестройка (`Refresh` → виртуальный `ShowAsset`) — на `OnObjectPropertyChanged` показанного
  объекта и на Undo / Redo. `FLevelTileAssetEditor` — окно заготовки (`ShowTile`); открывается через
  `UAssetDefinition_LevelTile` (двойной клик, «Open» в Content Browser). Тулбар (`ExtendToolbar` после кнопок ассета):
  «Room: …» (тип комнаты), высота в слоях (1–2) — `SetContext`; «Create Prefab» — `LevelTilePrefabs::CreatePrefab`
  ([LevelTilePrefabs.h](../../Source/TypicalShooterEditor/Public/LevelTileEditor/LevelTilePrefabs.h)): родитель —
  префаб заготовки, иначе общая (без фильтров, вес > 0) заготовка той же роли из `ULevelGenSettings::TemplateTileSet`
  (Project Settings → Game → Level Generation → Tiles, по умолчанию `DA_TileSet_GreyRooms`); Blueprint
  `BP_<имя без DA_>` (уникальное) в папке заготовки, ставится в `Prefab` одной транзакцией (Undo) и открывается.
- `FLevelTileSetAssetEditor` — окно набора (`UAssetDefinition_LevelTileSet`): слева вкладка Tiles (`SLevelTileSetList`:
  значок ошибок по непомеренной проверке, роль, имя, вес, фильтры; без пустых записей, по ролям), выбранная — во
  вьюпорте (`ShowTile` с набором), двойной клик открывает окно заготовки; «Next Variant» в тулбаре; Issues = `CheckSet`
  + проблемы выбранной (с её именем). Правка набора или любой его заготовки перестраивает окно. Базовый тулкит даёт
  подклассам `MakeLayout` и `GatherIssues`.
- `FLevelTileStyleAssetEditor` — окно стиля (`UAssetDefinition_LevelTileStyle`): мини-раскладка шаблонного набора
  (`TemplateTileSet`) в этом стиле (`ShowStyle`), Issues = `CheckStyle`; правка стиля перестраивает раскладку.

## Настройка контента
- Окна редактора: двойной клик по заготовке / набору / стилю в Content Browser.
  - Заготовка: справа Details (роль, префаб, вес, фильтры), внизу Issues; во вьюпорте — префаб на ячейке (белая —
    ячейка, серые — соседи, жёлтая — грань, оранжевая стрелка — +X префаба, коробка габаритов роли зелёная / красная).
    Тулбар: «Room: …» и «Layers» — в какой комнате и какой высоты показать кусок; «Create Prefab» — новый Blueprint
    рядом с заготовкой (наследник её префаба или серой заготовки роли), сразу в `Prefab`, открывается для правки.
    После компиляции префаба — любая правка заготовки (или Undo) перестраивает вьюпорт.
  - Набор: слева список заготовок по ролям (значок — ошибка / предупреждение), клик — во вьюпорт, двойной клик —
    окно заготовки; «Next Variant» — следующая той же роли; Issues — проблемы набора и показанной заготовки.
  - Стиль: мини-раскладка шаблонного набора в этом стиле; правка материалов / цветов сразу видна; Issues — материалы
    без параметров `Theme.*`.
  - Шаблонный набор: Project Settings → Game → Level Generation → Tiles → `Template Tile Set`.
- Ассеты: Content Browser → Miscellaneous → Data Asset → `LevelTile` / `LevelTileSet`. Набор указывается в биоме:
  `Rooms → Tile Set`. Роль без подходящей заготовки берётся из старых полей биома.
- Проверка заготовки: ПКМ по ассету → Asset Actions → Validate (или Data Validation при сохранении).
- Проверка всего контента без редактора:
  `UnrealEditor-Cmd.exe <uproject> -run=ValidateLevelTiles -unattended -nopause -NullRHI` (код выхода 1 при ошибках).
- Стиль: Data Asset → `LevelTileStyle`; в биоме — `Style`, в стиле арены — `Look → Tile Style`. Цвета стиля арены
  по-прежнему смешиваются с биомом по `BlendWeight`.
- Серый контент — генерируется `-run=ApplyLevelGenContent` ([ApplyLevelTilesContent.cpp](../../Source/TypicalShooter/Private/LevelGen/Tiles/ApplyLevelTilesContent.cpp)),
  в `/Game/LevelGen/Tiles`: заготовка `DA_Tile_*` на каждый серый кусок биома (полы по типам комнат — с фильтром
  `RoomKinds`, пять ниш, перила, решётка; 18 штук), набор `DA_TileSet_GreyRooms` (у `DA_Biome_Test` и
  `DA_Biome_Foundry`), стили `DA_TileStyle_TestHalls` / `_Foundry` / `_ArenaStyle_*` (темы биомов и стилей арен
  переезжают в них, встроенные темы очищаются). Старые поля биома остаются откатом. Ручные правки этих ассетов
  коммандлет перезаписывает.
- Мастерская `/Game/LevelGen/Lvl_TileWorkshop` (пересоздаётся тем же коммандлетом): превью стиля обоих биомов (второй —
  на +9000 по Y) и ряд превью заготовок набора (по X = −6000, шаг 1600 по Y), подписаны в Outliner
  `StylePreview_*` / `TilePreview_*`. Своя заготовка: создать ассет, перетащить `LevelTilePreview` на карту, указать
  `Tile` (и `Set` — листать варианты).

## Тесты
- `TypicalShooter.LevelTiles.RoleOfPiece`, `MatchesRole`, `MatchesRoomKinds`, `MatchesLayers`, `PickNone`, `PickFilteredFirst`, `PickWeighted`,
  `PickDeterministic` — чистая логика.
- `TypicalShooter.LevelTiles.BiomePrefab` — префаб куска из полей биома (откат, когда заготовки нет).
- `TypicalShooter.LevelTiles.BuiltFromSet` (голый мир): стены из заготовки, полы больших арен из заготовки с фильтром,
  остальные полы из биома, ниши только из набора. `BuiltSameTiles`: две сборки одного уровня ставят те же варианты стен.
- `TypicalShooter.LevelTiles.ThemeMaterialPerRole`, `ThemeMaterialFallback`, `ThemeBlendRoles` — материалы темы по ролям.
- `TypicalShooter.LevelTiles.StyleOverridesInline` — стиль-ассет вместо встроенной темы; `StyleBuilt` (голый мир):
  стены уровня в материале стиля биома, свет арен — в оттенке стиля арены.
- `TypicalShooter.LevelTiles.EnvelopeFloor`, `EnvelopeFaces` — габариты ролей держат серые куски и ловят сдвинутый pivot /
  масштаб; `ValidateGood`, `ValidatePrefab`, `ValidateGeometry`, `ValidateFilters` — проверки заготовки.
- `TypicalShooter.LevelTiles.MeasurePrefab`, `CheckInWorld` (голый мир) — замер серой полосы и перил, полоса в роли пола
  не держит игрока; `DataValidation` — `IsDataValid` заготовки.
- Коммандлет — ручная проверка (2026-12-10): на пустом контенте «0 assets», код 0; временная заготовка-пол с
  `ALevelGreyStripe` в `/Game/Developers` (создана Python-скриптом, удалена) — ошибка «Nothing in the prefab blocks
  pawns», код 1.
- `TypicalShooter.LevelTiles.TilePreview` — префаб на месте куска относительно превью, гексы ячейки и соседей, стойки
  грани, стрелка origin, коробка зелёная / красная; `TilePreviewVariants` — листание набора по роли.
- `TypicalShooter.LevelTiles.StylePreviewLayout` — в мини-раскладке есть все роли, кроме ниши, комната, коридоры,
  арена, высокая комната; `StylePreview` — куски каждой роли на превью, транзиентные, ячейка 0 в точке превью, стены и
  проёмы в материалах стиля, перестройка заменяет куски, удаление превью убирает их.
- `TypicalShooter.LevelTiles.CheckSet`, `CheckStyle` — проверки набора и стиля (стиль — с `MI_LevelTheme_Accent`).
- `TypicalShooter.LevelTiles.WorkshopFlow` (редактор, без PIE: превью — editor-only) — открывает `Lvl_TileWorkshop`: два
  превью стиля с мини-раскладкой, превью на каждую заготовку набора, все без проблем. В рендерящем редакторе сохраняет
  `Saved/Screenshots/WindowsEditor/LevelTilesWorkshop_Style.png` и `_Tiles.png` (unlit scene capture).
- Контент (2026-12-10): `ApplyLevelGenContent` — 18 заготовок, 3 стиля арен, 0 ошибок, превью мастерской без проблем;
  `ValidateLevelTiles` — 24 ассета, 0 ошибок, 0 предупреждений; `Run.Flow`, `LevelRooms.Flow`, `LevelStructures.Flow`,
  `ArenaPuzzles.Flow` зелёные на новом контенте.
- `TypicalShooter.LevelTileEditor.*` — окна редактора: `ModuleLoaded` (модуль `TypicalShooterEditor` загружен в
  редакторе; сам тест — в игровом модуле, чтобы падать без модуля); `TileScene`, `StyleScene` — превью-сцена окон без
  окна (заготовка в своём мире, ошибки с важностью, переиспользование превью; стиль на сером наборе, его проблемы);
  `TileEditorOpens` — ассет заготовки открывается в своём окне (не в общем редакторе Data Asset), три вкладки, префаб
  во вьюпорте, правка роли → проблемы в списке; `CreatePrefab` (родитель из префаба / общей заготовки шаблона, без
  шаблона роли — ничего), `TileContext` (тип комнаты и слои доходят до превью); `SetEditor` (набор в своём окне,
  список по ролям без пустых, выбор → вьюпорт, проблемы набора + заготовки, Next Variant по кругу, правка заготовки
  набора перестраивает); `StyleEditor` (стиль в своём окне, раскладка шаблонного набора в нём, правка → проблемы и
  раскладка заново); `Screenshots` — все три окна на сером контенте (рампа без проблем, набор из 18 заготовок,
  стиль литейной на раскладке); в рендерящем редакторе сохраняет `LevelTileEditor_Tile.png` / `_Set.png` / `_Style.png`
  в `Saved/Screenshots/WindowsEditor` (окна по очереди на передний план); `StableExposure` (в рендерящем редакторе:
  камера облетает рампу и стоит — яркость кадров ровная, неподвижные кадры не меняются).

## Ограничения и грабли
- Превью — editor-only акторы: в PIE их нет; смотреть мастерскую в редакторе.
- Окна перестраиваются по `OnObjectPropertyChanged` ассета (или заготовки набора) и Undo / Redo; перекомпиляция
  префаба сама окно не обновляет — тронуть любое поле или переоткрыть.
- Вьюпорт окон — с фиксированной экспозицией (`FixedEV100 = 0`): автоэкспозиция в маленькой превью-сцене не
  устаканивается, кадры прыгали между тёмным и светлым (мерцание при вращении).
- Тест окна, открывающий ассет, — только на ассете в пакете (`/Temp/...`, `RF_Public | RF_Standalone`): редактор
  ассетов не открывает транзиентные объекты.
- Куски превью стиля транзиентные: не сохраняются, после загрузки карты строятся заново в `OnConstruction`.
- `ALevelGreyEdge` по умолчанию без высоты (`WallHeight = 0`) — пустой; в заготовки стен годятся только его BP с высотой
  (`BP_GreyRoom_Wall` / `_Doorway`).
- Сцен-капчер в карте без запечённого неба тёмный — скриншоты мастерской сняты без освещения.
- Ниши из набора выбираются зерном куска, а не индексом слота: в тех же местах могут стоять другие ниши, чем до набора.

## Открытые задачи
- [ ] Фильтр «стена наружу / между блоками» (открытый вопрос).
- [ ] Свои наборы заготовок у стилей арен (вне рамок этой фичи).
- [ ] Подписи заготовок прямо над превью в мастерской (сейчас — имена в Outliner).

---
_Сверено с кодом: 2026-12-12_
