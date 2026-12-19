# Редактор ядер и составных структур

**Статус:** 🟡 в работе (ветка `feature/core-editor`): роли клеток ядра в данных; генерация учитывает `Free`, `Solid` / `Cover`, `SpawnPoint`, слоты по клеткам; в окне ядра — вкладка «Cells», роли и поворот во вьюпорте; готово к слиянию: ядра с ролями клеток и структуры (сборка, окно редактора, серый лазер-пропс); поведение лазера отложено.

## Что это
Ядро комнаты (`ULevelCoreTile`, LevelGenerationRules B1) сейчас — префаб плюс плоский список клеток `Footprint`: генератор
знает только, что эти клетки «заняты ядром». Фича даёт каждой клетке ядра **роль** (укрытие, сплошная, проходимая,
свободная, точка спавна / награды), которую учитывает генерация, и удобный редактор: в окне
ассета ядра гекс-сетка для разметки клеток и 3D-превью префаба с подсветкой ролей.

Тот же шаблон клеток описывает **составные структуры** из нескольких префабов в жёстком взаимном расположении —
первая из них лазерный излучатель + уловитель (пока статичные части; поведение луча — опасность и питание — отложено).

## Требования
- R1. Клетка шаблона — `FLevelTileCell` {осевое смещение от опорной, роль `ELevelTileCellRole`}:
  `Solid` (сплошная, непроходима), `Cover` (укрытие: непроходима, засчитывается в долю укрытий арены),
  `Walkable` (проходимый пол структуры, других тайлов нет), `Free` (проходима, генератор может поставить сюда свой тайл —
  укрытие, точку), `SpawnPoint` / `RewardPoint` (проходимы, в клетке стоит точка префаба). Роль `Hazard` (опасная клетка луча) —
  вместе с лазером, отложена. Ядро хранит `Cells` вместо `Footprint`; старые ассеты
  не мигрируют при загрузке — все ядра генерируются коммандлетами, они пересохранены с клетками `Solid`.
- R2. Генерация учитывает роли: в `FLevelCellOccupancy` ядро занимает все клетки, кроме `Free`; на `Free` могут встать
  укрытия и тайлы точек; клетки `Cover` идут в долю укрытий (`PlaceCover` ставит меньше своих); проходимость арены
  (`IsArenaWalkable`) считает `Solid` / `Cover` непроходимыми; клетки `SpawnPoint` ядра засчитываются блоку как места
  спавна (отдельных тайлов `SpawnPoint` ставится меньше, вплоть до нуля); награды без точки ядра не ставятся на его клетки
  (как сейчас), а `RewardPoint`-клетки дают точки наград.
- R3. Проверка шаблона (часть `LevelTileValidation::Check`): опорная (0, 0) есть, клетки связны (через любые роли),
  без повторов; у клетки `SpawnPoint` / `RewardPoint` в префабе есть компонент точки в её пределах (иначе ошибка); точка
  может стоять и на клетке другой роли (витрина на прилавке `Solid`), но на `Free` — предупреждение (туда может встать
  чужой тайл); слот префаба вне клеток шаблона — ошибка, на `Free`-клетке — предупреждение; габариты префаба и точки вне
  габаритов — как раньше, по коробке всех клеток (`LevelTileEnvelope::GetCore`).
- R3a. Слоты ядра — без роли клетки: клетка каждого слота **вычисляется** по его положению в префабе (с поворотом и
  местом ядра). Планировщик слотов головоломок получает слоты ядра по их настоящим клеткам (а не все на опорной):
  разносит триггеры по клеткам ядра, уровень «спокойствия» берёт по клетке слота. Отдельная роль «слот только для
  триггеров» не нужна — это виды слота (`Kinds`).
- R4. Редактор ядра (окно ассета, модуль `TypicalShooterEditor`): вкладка «Cells» — гекс-сетка (`SHhGridPanel` плагина):
  ЛКМ ставит клетку с ролью из палитры, ПКМ убирает, опорная отмечена, легенда цветов; кнопка «From Prefab» размечает
  `SpawnPoint` / `RewardPoint` по компонентам префаба; слоты префаба видны маркерами на своих клетках (цвет по видам,
  только просмотр); все правки — транзакции (Undo / Redo).
  3D-вьюпорт рисует клетки шаблона цветом их роли поверх префаба и перестраивается при каждой правке; переключатель
  поворота (0–5) показывает шаблон и префаб повёрнутыми, как их поставит генератор.
- R5. Составная структура — ассет `ULevelStructureTile` (роль тайла `Structure`): тот же шаблон `Cells` + `Parts`
  (префаб, смещение клетки, грань, куда смотрит +X). Набор тайлов стиля комнаты держит структуры записями роли
  `Structure`; чистый шаг `LevelRoomStructures::Place` (после ядер, до точек и укрытий) ставит их с шансом и лимитом на
  вид блока (арены и коридоры), детерминированно по сиду, только где все не-`Free` клетки лежат на свободных клетках пола
  блока (не рампы, не двери, проходимость арены сохраняется); клиенты ставят те же структуры.
- R6. Редактор структуры — то же окно, что у ядра (сетка клеток + список частей); части видны во вьюпорте на своих
  клетках и гранях; проверка: каждая часть стоит на клетке шаблона.
- R7. _(отложено, план — ниже «Отложено»)_ Лазер: части `ALevelLaserEmitter` и `ALevelLaserCatcher`; пока излучатель работает (`ULevelStateComponent`: есть
  питание или источников нет), луч идёт от излучателя к уловителю, обрывается первым препятствием (пешка, снаряд-блокер);
  пешка в луче получает урон за интервал (`IShotDamageReceiver`). Уловитель, пока на него падает луч, — источник питания
  (`IsPowering`) своей цели. Состояние луча реплицируется, клиент видит то же (Listen server + client).
- R8. Серый контент: ядро-пример с разными ролями клеток (по образцу `DA_Core_*`), серая структура-пример `DA_Structure_LaserProps`
  (излучатель и уловитель как статичные части, без поведения) в наборах коридора и арены; коммандлет `-run=ApplyLevelGenContent`; `-run=ValidateLevelTiles` без ошибок.

**Вне рамок:** ядра и структуры на двух слоях (роль клетки «рампа / лестница»); обход опасных клеток навигацией врагов;
зеркала / перенаправление луча; использование лазера генератором как усложнения на пути (решаем после R7, см. вопросы);
настоящие (не серые) ассеты.

**Открытые вопросы:**
- Что лазерный уловитель питает в сгенерированном уровне: дверь / точку награды (луч надо не перекрывать) или лазер —
  преграда, которую выключает механизм (питание излучателя)? Пока генератор ставит лазеры всегда включёнными, без цели.

## План итераций
- [x] 1. `FLevelTileCell` / `ELevelTileCellRole`, `ULevelCoreTile::Cells` вместо `Footprint` + пересохранение ядер, повороты клеток —
  тест: `TypicalShooter.LevelCores.CellRoles`
- [x] 2. Занятость по ролям: `Free` не занимается ядром, укрытия / точки встают на неё — тест: `TypicalShooter.LevelCores.FreeCells`
- [x] 3. Проходимость арены и доля укрытий учитывают `Solid` / `Cover` клетки ядра — тест: `TypicalShooter.LevelCores.CoverCells`
- [x] 4. `SpawnPoint` клетки ядра засчитываются блоку, тайлов спавна меньше — тест: `TypicalShooter.LevelCores.SpawnCells`
- [x] 5. Проверка ролей клеток и слотов по компонентам префаба (R3) — тест: `TypicalShooter.LevelTiles.CoreCellValidation`
- [x] 6. Клетки слотов ядра вычисляются, планировщик головоломок видит их по своим клеткам (R3a) — тест:
  `TypicalShooter.ArenaPuzzles.CoreSlotCells`
- [x] 7. Редактор: модель сетки клеток (чистая: ЛКМ / ПКМ / палитра / «From Prefab» / транзакции) — тест:
  `TypicalShooter.LevelTileEditor.CoreCells`
- [x] 8. Редактор: вкладка «Cells» (`SHhGridPanel`) в окне ядра — тест: `TypicalShooter.LevelTileEditor.CoreCellsTab` (+ скриншот)
- [x] 9. Редактор: подсветка ролей и поворот во вьюпорте — тест: `TypicalShooter.LevelTileEditor.CoreOverlay` (+ скриншот)
- [x] 10. `ULevelStructureTile` (роль `Structure`, части), проверка частей — тест: `TypicalShooter.StructureTiles.Template`
- [x] 11. Чистая расстановка структур по блокам (шанс, лимит, сид, свободные клетки) — тест: `TypicalShooter.StructureTiles.Place`
- [x] 12. Сборщик ставит части структур (сервер и клиенты) — тест: `TypicalShooter.StructureTiles.Built`
- [x] 13. Редактор структуры: список частей, части во вьюпорте — тест: `TypicalShooter.LevelTileEditor.StructureParts`
- [x] 14. Серый контент (ядро с ролями, `DA_Structure_LaserProps`), валидация, PIE `LevelRooms.Flow` / `Run.Flow` — тест:
  `TypicalShooter.LevelStructures.GreyContent`

### Отложено (лазер, R7)
- [ ] L0. Роль клетки `Hazard` (проходима, опасна), генератор и редактор её знают — тест: `TypicalShooter.LevelCores.HazardCells`
- [ ] L1. Лазер: излучатель / уловитель, луч, урон, уловитель как источник — тест: `TypicalShooter.LevelLaser.Beam` (bare world)
- [ ] L2. Лазер по сети — тест: `TypicalShooter.LevelLaser.Flow` (PIE, listen server + client)
- [ ] L3. `DA_Structure_Laser` с поведением вместо статичного примера; как генератор использует лазер (открытый вопрос)

## Как устроено
- **Клетки шаблона** (итерация 1, `LevelGen/Tiles/LevelTileCell.h`): `FLevelTileCell` {`Offset`, `Role`
  `ELevelTileCellRole`}; `LevelTileCells::Place(Cells, Anchor, Steps)` → `FLevelPlacedTileCell` {клетка уровня, роль}:
  повороты — `LevelCoreFootprint::Rotate`, повтор смещения оставляет первую роль, пусто = опорная `Solid`;
  `MakeSolid` / `GetOffsets` — переход со списка смещений. `ULevelCoreTile::Cells` (`GetCells` — клетки, `GetPlacedCells` —
  с ролями). Старое поле `Footprint` не читается: ассеты ядер (`DA_Core_*`, `DA_Tile_Slums_Core_*`) пересохранены
  `-run=ApplyLevelGenContent` с клетками `Solid`.
  Каталог серых ядер (`FLevelGreyCoreEntry::Footprint`) пока задаёт смещения, коммандлеты пишут их клетками `Solid`.

- **Свободные клетки** (итерация 2): `FLevelCorePlacement` хранит роли своих `Cells` (`Roles`, заполняет
  `LevelRoomCores::FindFits`); `GetTakenCells()` — все, кроме `Free`. Отпечаток целиком (с `Free`) должен лежать на полу
  комнаты, но сборщик занимает в `FLevelCellOccupancy` и считает клетками ядра (`IsCoreCell`) только занятые: на `Free`
  встают укрытия, тайлы спавна и наград; `KeepRoom` (место под тайлы наград / спавна) тоже считает `Free` свободными.

- **Непроходимые клетки и укрытия** (итерация 3): `LevelTileCells::IsBlocking` (`Solid`, `Cover`);
  `FLevelCorePlacement::GetBlockingCells` / `GetCellsOf`. Сборщик помечает их в `FLevelCellOccupancy::MarkBlocked`
  (`Cover` — ещё и как укрытие, `CountCover`). `LevelRooms::IsArenaWalkable(Layout, Arena, Blocked)` не ходит через
  помеченные клетки и не требует до них дойти; `PlaceCover` проверяет проходимость с ними и начинает счёт доли укрытий
  арены с клеток `Cover` ядра. `LevelRoomCores::Place` отбрасывает места ядра, которые разрезают арену (`KeepWalkable`).
  `TileOccupancy.NoOverlap` после этого: клеток ядер 154 из 582 клеток арен (было 147).

- **Клетки спавна** (итерация 4): `LevelRoomCores::CountCells(Placements, Block, Role)`;
  `ALevelRoomsBuilder::GetSpawnTileCounts` (теперь public) вычитает клетки `SpawnPoint` ядра блока из числа тайлов спавна
  стиля арены (не меньше 0). Клетки `SpawnPoint` ядро занимает, тайлы туда не встают; сами точки спавна берутся из
  компонентов префаба ядра, как раньше (соответствие клетки и компонента — итерация 5).

- **Проверка ролей** (итерация 5, `LevelCoreValidation::Check` с замером префаба): `LevelCoreFootprint::FindOffset(Local,
  Geometry)` — клетка шаблона под точкой в системе префаба (начало = центр пола опорной, без поворота). Клетка
  `SpawnPoint` / `RewardPoint` без своей точки — ошибка; точка на `Free` — предупреждение; слот вне клеток ядра — ошибка
  (с координатами клетки), на `Free` — предупреждение.

- **Слоты по клеткам** (итерация 6, `LevelGen/Rooms/LevelCoreSlots.h`, чисто): `LevelCoreSlots::GetCell` — клетка слота =
  `FindOffset` его места в префабе, повёрнутая с ядром и сдвинутая к опорной; `GroupByCell` — слоты по клеткам.
  `ALevelRoomsBuilder::GatherSlotCarriers` даёт планировщику по носителю на каждую клетку ядра со слотами (раньше — один
  на опорной), уровень «спокойствия» — по клетке слота.

- **Правки клеток** (итерация 7, модуль `TypicalShooterEditor`, `LevelTileEditor/LevelCoreCellsEdit.h`):
  `GetRole`, `Paint(Core, Offset, Role)` (пустое ядро сначала получает опорную `Solid`; та же роль — ничего),
  `Erase` (опорную нельзя), `FillFromPrefab(Core, Geometry)` — клетки под точками префаба становятся `SpawnPoint` /
  `RewardPoint`, если их нет или они `Free` / `Walkable` (`Solid` / `Cover` с точкой — конструкция, остаются). Каждая
  правка — одна транзакция (`Modify`, Undo / Redo) и `PostEditChangeProperty(Cells)`, по нему окно перестраивается.
  Модулю добавлена зависимость `HarhalHexagonalGrid`.

- **Вкладка «Cells»** (итерация 8): `FLevelTileAssetEditor` для `ULevelCoreTile` регистрирует вкладку `CellsTabId` со
  своей раскладкой (`LevelCoreAssetEditor_Layout_v1`: вьюпорт | клетки над деталями и проблемами).
  `SLevelCoreCellsPanel` — палитра ролей (цвета `LevelCoreCellColors`), кнопка From Prefab и гекс-сетка смещений на 3
  кольца вокруг опорной (`SHhGridPanel` из плагина, ячейки `SLevelCoreCell`, сетка масштабируется под вкладку). ЛКМ —
  закрасить ролью кисти, ПКМ — стереть; ячейки читают роль из ассета при отрисовке, так что Undo / правка в Details
  видны сразу. Ось: +X вправо, +Y вниз, как во вьюпорте сверху.
  Слоты префаба — золотые метки с числом на своих клетках (`GetSlotCount`: `LevelCoreSlots::GroupByCell` без поворота,
  пересчёт при смене префаба), только просмотр.

- **Вьюпорт ядра** (итерация 9): `ALevelTilePreview` для ядра ставит префаб как строитель (`LevelTilePreviewCore::GetTransform`
  = `GetCoreTransform` с опорной на (0, 0, 0)), поворачивает его на `CoreRotation` и рисует клетки
  (`LevelTilePreviewCore::DrawCells`: заливка `DrawMesh` + контур цветом роли `LevelTileCells::GetColor`, общие с сеткой
  вкладки). Рамка габаритов — `LevelTileEnvelope::GetFor` (у ядра — по всем клеткам; раньше превью рисовало рамку одной
  клетки). Панель инструментов окна ядра: «Rotation» 0–5 (`FLevelTileAssetEditor::SetCoreRotation`).

- **Общая база** (рефакторинг перед структурами): `Cells`, `GetCells`, `GetPlacedCells` живут в абстрактном
  `ULevelCellsTile` (`LevelGen/Tiles/LevelCellsTile.h`), от него — `ULevelCoreTile` (и `ULevelStructureTile`). Правки
  клеток, вкладка «Cells», вьюпорт и поворот работают с любым `ULevelCellsTile`. Ассеты не пересохранялись: свойство
  ищется по имени во всей иерархии классов.

- **Структура** (итерация 10, `LevelGen/Tiles/LevelStructureTile.h`): роль тайла `ELevelTileRole::Structure`,
  `ULevelStructureTile : ULevelCellsTile` с `Parts` (`FLevelStructurePart`: префаб, `Offset`, `Facing` 0–5 — грань, куда
  смотрит +X). `PlaceParts(Anchor, Steps)` поворачивает клетки частей как `LevelTileCells::Place`, грани — на те же шаги;
  `GetPartTransform` — пол клетки, +X к грани. Собственный `Prefab` у структуры не используется.
  Проверка `LevelStructureValidation::Check` (из `LevelTileValidation::Check`, вместо «No prefab»): роль `Structure` не
  на ассете структуры, нет частей, часть без префаба или вне клеток — ошибки; часть на `Free` — предупреждение.
  Тесты области — `StructureTiles.*` (`LevelStructures.*` уже занято фичей LevelStructures).

- **Расстановка структур** (итерация 11, `LevelGen/Rooms/LevelRoomStructures.h`, чисто): кандидаты — записи роли
  `Structure` набора стиля блока (`GatherCandidates`, тип кандидата общий с ядрами, `FLevelCoreCandidate`, выбор —
  `LevelRoomCores::TakeByWeight`). `Place` — в аренах и коридорах до `MaxPerArena` / `MaxPerCorridor` попыток, каждая с
  шансом (`FLevelRoomsParams::Structures`, `FLevelStructureChances` в профиле раскладки; по умолчанию 0.5 / 1 и 0.25 / 1),
  свой поток случайности на блок от сида. Подходит место (`FindFits`), где занятые клетки (`Solid` / `Cover` /
  `Walkable` / точки) лежат на свободном полу блока (не рампа, не лестница, не дверь, не занято — `FLevelStructureSpace`:
  клетки ядер), `Free` — в блоке вне рамп и лестниц; блок остаётся проходимым (`LevelRooms::IsArenaWalkable`, годится и
  для коридора) и сохраняет `KeepFree` свободных клеток под тайлы точек. Поставленная структура занимает свои клетки для
  следующих попыток.

- **Сборщик и структуры** (итерация 12, `LevelRoomsBuilderStructures.cpp`): `PlaceStructures` сразу после `PlaceCores`
  (наборы блоков — общий `GetBlockTileSets`), сид `Salt(Layout.Seed, "LevelRoomStructures")`; занято — клетки
  `Occupancy` (структура уровня + ядра), запас блока = его награды (кроме лифтовых) + тайлы спавна стиля
  (`GetSpawnTileCounts`). Поставленные структуры забирают клетки (`Claim(..., Structure)`, `MarkBlocked`; `Cover` —
  как укрытие). `SpawnStructures` после `SpawnCores` спавнит части (`PlaceParts` → `GetPartTransform` со смещением
  уровня), красит темой и лампами. Всё это в `BuildPieces` — на сервере и клиентах одинаково. У частей пока нет слотов
  головоломок (носители — только тайлы, укрытия и ядра).

- **Окно структуры** (итерация 13): то же окно тайла, что у ядра (вкладка «Cells», поворот). Список частей — массив
  `Parts` в Details. На сетке каждая часть — голубая стрелка из центра своей клетки к грани, куда смотрит её +X
  (`SLevelCoreCellsPanel::GetPartFacings`). Во вьюпорте `ALevelTilePreview::RebuildParts` на каждой перестройке заново
  создаёт по `UChildActorComponent` на часть (`PlaceParts` от клетки (0, 0, 0) с поворотом превью). Ошибки частей
  (`LevelStructureValidation`) — во вкладке Issues.

- **Серый контент** (итерация 14, `-run=ApplyLevelGenContent`): `FLevelGreyCoreEntry::Roles` задаёт роли клеток ядра
  каталога (`GetCells`; не указано = Solid): у ритуального зала алтарь — Solid, клетки порталов — SpawnPoint (они
  вычитаются из числа люков стиля, R2). `DA_Structure_LaserProps` — излучатель `ALevelGreyLaserEmitter` и уловитель
  `ALevelGreyLaserCatcher` (`LevelGreyLaserProps.h`, без поведения) друг напротив друга через Free-клетку; роль
  `Structure` попадает в сеты арен и коридора (`IsPlacedIn`; сет коридора собирается для вида `Normal`).

Отправные точки дальнейших итераций: `LevelGen/Tiles/LevelCoreTile.h`, `LevelCoreFootprint.h`,
`LevelGen/Rooms/LevelRoomCores.h`, `LevelCellOccupancy.h`, `LevelRoomCover.h`, `LevelRoomsBuilderCores.cpp`,
редактор `Source/TypicalShooterEditor/Private/LevelTileEditor/`.

## Настройка контента
_Будет заполнено._

## Тесты
- `TypicalShooter.LevelCores.CellRoles` — роли клеток при повороте, повтор смещения, ядро без клеток, миграция
  смещений в `Solid` (`MakeSolid`).
- `TypicalShooter.LevelCores.FreeCells` — 6 сидов, ядро «Solid + 2 Free» в аренах: ядро занимает одну клетку, свободные
  не его, на части из них стоят другие тайлы.
- `TypicalShooter.LevelCores.CoverCells` — проходимость с закрытыми клетками; стена из трёх `Solid` не разрезает арену
  (40 сидов); клетки `Cover` ядра входят в долю укрытий арены.
- `TypicalShooter.LevelCores.SpawnCells` — 6 сидов, ядро с двумя клетками `SpawnPoint`, стиль хочет 3 тайла спавна:
  арене с ядром — 1.
- `TypicalShooter.LevelTiles.CoreCellValidation` — `FindOffset` на 25 клетках; клетки точек без точек, точка на `Solid` /
  `Free`, слот на клетке ядра / на `Free` / вне клеток.
- `TypicalShooter.ArenaPuzzles.CoreSlotCells` — слоты на опорной / правой / верхней правой клетке, без поворота и с поворотом.
- `TypicalShooter.LevelTileEditor.CoreCells` — закраска, повтор, перекраска, удаление (не опорной), Undo / Redo,
  уведомление окна, «From Prefab» на пьедестале (`Solid` остаётся, `Walkable` → `RewardPoint`).
- `TypicalShooter.StructureTiles.Template` — роль, расстановка частей с поворотом (клетки и грани), трансформ части,
  проверки (без замечаний / `Free` / вне клеток / без префаба / без частей / роль на простом тайле).
- `TypicalShooter.StructureTiles.Place` — по сидам: только арены / коридоры, не больше лимита, шаблон на месте, пол
  блока без рамп / лестниц / дверей / занятых клеток, проходимость, запас свободных клеток, детерминизм, шанс 0.
- `TypicalShooter.StructureTiles.Built` — сборщик с лазером в стиле арен: части на клетках с гранями, клетки заняты
  ролью `Structure`, на них нет тайлов точек, ядер и укрытий, тот же сид — те же места.
- `TypicalShooter.LevelTileEditor.StructureParts` — окно структуры: стрелки частей на сетке, части во вьюпорте на
  клетках с гранями (с поворотом и без), часть вне клеток — ошибка в Issues, удалённая часть пропадает.
- `TypicalShooter.StructureTiles.GreyContent` — серое ядро ритуала с клетками спавна, лазер-пропс из двух частей лицом
  друг к другу без замечаний, в сетах коридора и арены, не в магазине.
- `TypicalShooter.LevelTileEditor.CoreCellsTab` — вкладка есть только у ядра, 37 ячеек, ЛКМ / ПКМ правят ассет, опорная
  не стирается, From Prefab, метки слотов ритуального ядра по клеткам. `LevelTileEditor.Screenshots` снимает и окно ядра (`LevelTileEditor_Core.png`, ядро `DA_Core_Conference`).
- `TypicalShooter.LevelTileEditor.CoreOverlay` — клетки ядра во вьюпорте (заливка цветом роли), поворот двигает клетки и
  префаб, новая клетка видна после перестройки.

## Ограничения и грабли
- Ядро, сделанное вручную до этой фичи, теряет отпечаток (поле `Footprint` больше не читается): такие ассеты пересобирать
  коммандлетом или размечать заново. Редирект `[CoreRedirects]` на `Footprint_DEPRECATED` не сработал при загрузке.

## Открытые задачи
- [ ] ...

---
_Сверено с кодом: 2026-12-19_
