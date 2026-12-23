# Биом «Трущобы»

**Статус:** 🗄️ **архив.** 2026-12-21 удалены генератор (`Private/LevelGen/Slums/`, `-SlumsOnly`), его тесты, набор, тема,
ядра, тайлы и `Lvl_SlumsWorkshop` ([ContentCleanup](../ContentCleanup.md)). Остались 10 префабов
`/Game/LevelGen/Slums/Prefabs/BP_Slums_*` — родители префабов стиля коридора `RoomStyles/Corridors/Slums` биома забега —
и нужная им часть `PA_UrbanCity`; правятся вручную. Тег `LevelTheme.Keep` остаётся в коде; `KitParts` удалены
2026-12-23: детали — обычные меши в блюпринтах ([NoConstantsInCode](NoConstantsInCode.md)).
Всё ниже — история фичи.

> **Генераторы удалены (2026-12-21, [RemoveGenerators.md](RemoveGenerators.md)).** Коммандлеты `-run=Apply*Content` /
> `ImportHudAssets` и их `.cpp`, упомянутые ниже, больше не существуют: ассеты, которые они создали, правятся руками в
> редакторе. Упоминания — история того, как ассеты появились.

> **2026-12-15:** данные биома переделаны ([BiomeSettings](BiomeSettings.md)): тема — ассет `ULevelTheme`, у каждой комнаты свой стиль
> (`ULevelRoomStyle`: набор тайлов с ядрами, оверрайды материалов, высота, `ULevelEncounter`); отдельного декора и
> ниш больше нет. Требования и план ниже — история фичи; «Как устроено» описывает текущий код.

## Что это
Первый биом забега — трущобы: улицы и дворы из постапокалиптичного пака `PA_UrbanCity` (Fab). Комнаты и коридоры
строятся тем же генератором, но вместо серых кусков — заготовки тайлов из мешей пака: кирпичные и бетонные стены с
трубами, щитками и кондиционерами, бетонные / асфальтовые полы, мусор, бочки, покрышки, ларёк-магазин.

Решение пользователя (2026-12-13): меши и материалы пака берутся **как есть, временно** — вразрез с
[ArtDirection.md](../ArtDirection.md) (реалистичные меши там исключены); стилизацию (пиксельные текстуры, палитра) делаем
позже. Из пака в репозитории остаётся только используемое.

## Требования
- R1. Меш куска может сохранить свои материалы: тема уровня (`FLevelPieceSpawner::ApplyTheme` / `ApplyColors`) не трогает
  меш-компоненты с тегом `LevelTheme.Keep`.
- R2. Серые акторы (`ALevelGreyBox` и наследники) несут список деталей `KitParts` {меш, трансформ, сохранять материал,
  коллизия}; после своей геометрии ставят их меш-компонентами. Так заготовка = серая основа роли (габариты, коллизия,
  точки, слоты) + меши пака поверх.
- R3. Текстурный материал темы `M_LevelTheme_Textured`: текстуры в мировых координатах (куски — растянутые кубы, их UV не
  годятся), цвет `Theme.Base` умножает текстуру (стили арен по-прежнему тонируют). Инстансы с текстурами пака: бетонный
  пол, асфальт, кирпичная стена, металл — для стиля `DA_TileStyle_Slums`.
- R4. Набор `DA_TileSet_Slums`: все роли, которые генератор ставит (пол по видам комнат, рампа, стена, проём, полосы,
  скос, перила, решётка, ниши, декор, угловой декор, колонна, стена с нишей, точки врагов / награды), по 1–3 варианта
  стены и декора; ни одной ошибки `LevelTileValidation` (`-run=ValidateLevelTiles`).
- R5. Ядра комнат трущоб (`ULevelCoreTile`, согласовано 2026-12-13), у каждого точки награды / врагов и слоты триггеров,
  как у серых ядер: **Ларёк** (магазин: прилавок, три товара), **Гараж-тайник** (комната с наградой: ворота, верстак,
  награда на столе), **Цех** (большая арена: станки, сварка, прожектор), **Свалка** (большая арена: покрышки, мусор,
  бочки), **Сток канализации** (малая арена: трубы, решётки, бочки).
- R6. ~~Биом `DA_Biome_Slums` («Slums»): набор и стиль трущоб, стили комнат и арен существующие (враги, волны) с
  переопределением вида под трущобы; первый уровень забега `DA_Run_Default` — только трущобы.~~ Заменено биомами
  забега ([RunBiomes.md](RunBiomes.md), R5).
- R7. Всё делает коммандлет `-run=ApplyLevelGenContent` (ручные правки ассетов перезаписываются).
- R8. В git (LFS) из `Content/ThirdParty/PA_UrbanCity` — только то, на что ссылается закоммиченный контент (меши, материалы,
  текстуры); остальное в репозиторий не попадает (локальная копия пака не удаляется — изменено 2026-12-14).

**Вне рамок:** стилизация под пиксель-арт и палитру, свой свет / туман биома, новые враги, звук.
**Открытые вопросы:** нет.

- R9. Исходники оставшихся текстур пака уменьшены до 1024 px (решение 2026-12-13: размер репозитория / LFS).

## План итераций
- [x] 1. Тег `LevelTheme.Keep`: тема не трогает помеченные меши — тест `TypicalShooter.LevelTiles.ThemeKeepsTagged`
- [x] 2. `KitParts` у `ALevelGreyBox` — тест `TypicalShooter.LevelTiles.KitPartsBuilt`
- [x] 3. `M_LevelTheme_Textured` + инстансы пака, стиль `DA_TileStyle_Slums` — тест `TypicalShooter.LevelTiles.SlumsStyleValid` (скриншот превью — с итерацией 4)
- [x] 4. Стены, проёмы, полы, рампа, полосы, скос трущоб, мастерская `Lvl_SlumsWorkshop` — тесты `TypicalShooter.LevelTiles.SlumsSetValid`, `SlumsWorkshopFlow` (перила / решётка — серые по умолчанию: `ALevelRailing` / `ALevelGrate` не серые коробки, кит на них не повесить)
- [x] 5. Декор, угловой декор, ниши, стена с нишей, точки врагов / награды — тесты `SlumsSetValid`, `TypicalShooter.LevelTiles.KitPropWithoutBox` (колонна — серая по умолчанию; вид в игре — с итерацией 7)
- [x] 6. Ядра Ларёк, Гараж-тайник, Цех, Свалка, Сток канализации (6 и 6a слиты: один шаг генерации) — тесты
  `TypicalShooter.LevelTiles.SlumsCores`, `SlumsSetValid`, снимки `SlumsWorkshop_Core1..5`
- [x] 7. ~~Биом `DA_Biome_Slums`, первый уровень забега — тест `TypicalShooter.Run.SlumsFirstLevel`~~ (удалено в RunBiomes), `Run.Flow` (скриншоты `RunFlow_Entrance` / `_FirstArena`)
- [x] 8. Используемая часть пака (227 файлов, 192 МБ вместо 2.9 ГБ), текстуры до 1K, LFS — проверка: `ValidateLevelTiles`, тесты `TypicalShooter.LevelTiles.*`, `TypicalShooter.Run.*`

## Как устроено
- Тег `FLevelThemeColors::KeepMaterialTag` (`LevelTheme.Keep`): `FLevelPieceSpawner::ApplyTheme` / `ApplyColors`
  ([LevelPieceSpawnerTheme.cpp](../../Source/TypicalShooter/Private/LevelGen/Rooms/LevelPieceSpawnerTheme.cpp)) пропускают
  меш-компоненты с ним — ни материала роли, ни динамических инстансов с цветами.
- `FLevelKitPart` (удалён) {меш, трансформ,
  `bKeepMaterial`, `bCollision`}; `ALevelGreyBox::KitParts` строятся после `BuildGeometry` и пересоздаются вместе с
  серыми коробками. Сохраняемая деталь получает тег `LevelTheme.Keep`; коллизия — BlockAll или никакой.
- Контент трущоб — [Private/LevelGen/Slums/](../../Source/TypicalShooter/Private/LevelGen/Slums/) (`SlumsContent`), шаг
  `-run=ApplyLevelGenContent` (только трущобы: `-SlumsOnly`). Ассеты — `/Game/LevelGen/Slums`.
- `M_LevelTheme_Textured`: текстура `Kit.Diffuse` в трёх проекциях мировой позиции / `Kit.TileSize` (см), веса — нормаль
  грани в 8-й степени (нормаль из `DDX` / `DDY` мировой позиции: у серых мешей вершины общие, сглаженные нормали мешали
  проекции пятнами; 8-я степень — чтобы стены под 30° / 60° не ловили растянутую боковую проекцию); умножена на `lerp(Theme.Base, Theme.Accent, Theme.AccentShare) × Theme.Shade`, эмиссия `Theme.Emissive`
  (те же параметры, что у `M_LevelTheme`, — цвета стилей арен доходят). Инстансы `MI_Slums_*`: `Street` (грунт /
  асфальт), `Tiles` и `Pattern` (плитка), `Plaster` (штукатурка), `Concrete` (бетон). Тайлящихся текстур в паке мало:
  большинство — атласы под UV своих мешей.
- Тема `DA_Theme_Slums` ([ApplySlumsMaterials.cpp](../../Source/TypicalShooter/Private/LevelGen/Slums/ApplySlumsMaterials.cpp)):
  мастер-материал `Plaster` (стены и проёмы), светлый базовый цвет, ржавый акцент, тёплый свет.
- Заготовки ([ApplySlumsTiles.cpp](../../Source/TypicalShooter/Private/LevelGen/Slums/ApplySlumsTiles.cpp)) — блюпринты
  серых классов `BP_Slums_*` (`/Game/LevelGen/Slums/Prefabs`) с `KitParts`, тайлы `DA_Tile_Slums_*`, набор
  `DA_TileSet_Slums` (`/Game/LevelGen/Slums/Tiles`). Меши пака, вешаемые на стену, лежат вдоль X, спиной к Y = 0, торчат
  в −Y: поворот −90° ставит их на внутреннюю (−X, клетка стены) сторону. Пол — серый гекс (`SlabDepth` 40) + треснувший
  асфальт; стены: голая (вес 2), трубы, щитки с лампой, кондиционер; проём — металлическая рама с двух сторон;
  рампа и скос — серые в материалах стиля; перила и решётка — те же стена / пол в своём варианте места.
- Точки ([ApplySlumsDecor.cpp](../../Source/TypicalShooter/Private/LevelGen/Slums/ApplySlumsDecor.cpp)): точка врагов
  (`SpawnPoint`) — серый люк + конусы, точка награды (`RewardPoint`) — серый постамент + коробки. Настенного декора и ниш
  больше нет (BiomeSettings T2b): детали пака висят на вариантах стен.
- Ядра ([ApplySlumsCores.cpp](../../Source/TypicalShooter/Private/LevelGen/Slums/ApplySlumsCores.cpp)) — блюпринты
  `BP_Slums_Core_*` серых ядер (`LevelGreyCores.h`: точки награды / врагов, слоты триггеров, отпечаток и виды комнат
  берутся оттуда) с деталями пака поверх серых коробок; тайлы `DA_Tile_Slums_Core_*` без своих стилей (стили комнаты —
  из списков биома):
  - **Kiosk** (магазин, серый `Counter`): прилавок `CounterTable` поверх серого, полки `Counter` позади, жестяной навес
    на стойках лесов, лампа;
  - **Garage** (комната с наградой, серый `Safe`): металлический шкаф перед серым сейфом, ворота за ним, награда на
    верстаке (точку награды блюпринт поднимает на 102 от места серого ядра), инструменты, покрышки;
  - **Workshop** (большая арена, серый `Conference`): ряд из десяти металлических столов над серой балкой, станки у
    первой и третьей клеток, сварка, прожектор;
  - **Junkyard** (большая арена, серый `Ritual`): алтарь в куче грунта, обелиски — башни из покрышек, хлам вокруг
    (мимо порталов);
  - **Sewer** (малая арена, серый `Accounting`): столы — бетонные блоки, большая труба вдоль, бочки, решётка под
    наградой.
- Биом трущоб в забеге — `/Game/Levels/Biomes/Tier1/Slums/Common/DA_Biome_Slums` из [RunBiomes.md](RunBiomes.md). Прежний биом с копиями
  стилей (`Slums/Styles`, `DA_TileSet_Slums_<стиль>`) удалён 2026-12-20; ядра трущоб остаются в `DA_TileSet_Slums`.
- `Lvl_SlumsWorkshop` ([ApplySlumsWorkshop.cpp](../../Source/TypicalShooter/Private/LevelGen/Slums/ApplySlumsWorkshop.cpp)):
  превью темы (набор + тема трущоб), ряд превью тайлов (шаг 1600) и отдельный ряд ядер (шаг 3200: до трёх клеток),
  пересоздаётся каждым прогоном.

## Настройка контента
- Ассеты трущоб — только коммандлетом (`-run=ApplyLevelGenContent`, быстрее `-SlumsOnly`): ручные правки в
  `/Game/LevelGen/Slums` перезаписываются.
- Новые меши пака в заготовках: после генерации в репозиторий добавить их зависимости и уменьшить новые текстуры
  ([SourceArt/PackSubset](../../SourceArt/PackSubset/)):
  1. `python -I SourceArt/PackSubset/pack_closure.py ThirdParty/PA_UrbanCity` — список используемых файлов пака
     (`Saved/PackClosure.txt`: ссылки `/Game/ThirdParty/PA_UrbanCity/...` в закоммиченных ассетах и рекурсивно в самом паке);
  2. `UnrealEditor-Cmd <uproject> -EnablePlugins=PythonScriptPlugin -run=pythonscript -script=<проект>/SourceArt/PackSubset/shrink_textures.py -unattended -nopause -NullRHI`
     — исходники текстур из списка ≤ 1024 px (`ResizeTextureSource`, LODBias правит движок);
  3. `git add --pathspec-from-file=Saved/PackClosure.txt`.
  Сначала закоммитить (или `git add`) новые ассеты трущоб — список строится по отслеживаемым файлам.

## Тесты
- `TypicalShooter.LevelTiles.ThemeKeepsTagged` — голый мир: помеченный меш сохраняет свой материал, непомеченный
  получает материал роли (динамический инстанс с цветом).
- `TypicalShooter.LevelTiles.KitPartsBuilt` — голый мир: по компоненту на деталь, трансформ, тег, коллизия; пересборка
  не дублирует детали.
- `TypicalShooter.LevelTiles.SlumsStyleValid` — сгенерированный стиль без замечаний `CheckStyle`, материалы ролей —
  инстансы `M_LevelTheme_Textured` с текстурой пака (после `-run=ApplyLevelGenContent`).
- `TypicalShooter.LevelTiles.KitPropWithoutBox` — удалён вместе с `ALevelGreyProp` (2026-12-15); детали кита на серой коробке
  проверяет `KitPartsBuilt`.
- `TypicalShooter.LevelTiles.SlumsSetValid` — каждый тайл набора без ошибок `CheckInWorld`, есть все обязательные роли.
- `TypicalShooter.Run.Flow` (см. [Run.md](Run.md)) — `RunFlow_Entrance.png` и `RunFlow_FirstArena.png` показывают
  трущобы на первом уровне.
- `TypicalShooter.LevelTiles.SlumsCores` — пять ядер в наборе: тайл ядра, блюпринт нужного серого ядра с деталями
  пака, отпечаток и `bAllowsDoorCells` (в стилях забега ядра трущоб пока не стоят).
- `TypicalShooter.LevelTiles.SlumsWorkshopFlow` — мастерская в редакторе: превью стиля и тайлов без замечаний; в
  рендерящем редакторе — `SlumsWorkshop_Style.png`, `_Tiles1..3.png`, `_Core1..5.png`. Снимки (`Tests/SceneShotTestUtils.h`, общий с
  `WorkshopFlow`) ждут компиляции шейдеров и подгрузки текстур.

## Ограничения и грабли
- Коммиты итераций 3–7 ссылаются на пак, который попал в git только в итерации 8: собирать надо с её коммита.
- Остальной пак (карты, ~470 файлов) лежит локально неотслеживаемым — его не добавлять (`git add Content/` запрещён,
  только по списку).
- Новый префаб (`MakePrefab`) в первом прогоне коммандлета ещё не отдаёт свои настройки CDO превью той же сессии
  (стены без геометрии, пол толщиной 1000): после добавления заготовок прогнать `-run=ApplyLevelGenContent` второй раз.
- Превью стиля в мастерских (и серой тоже) на снимках без темы — у кусков материал префаба; поэтому вид проверяется на
  уровне (`Run.Flow`).
- Пак реалистичный (исходные текстуры до 8K, у нас 1K; сотни–тысячи треугольников на проп) — временное решение, см. «Что это».

## Открытые задачи
- [ ] Стилизация трущоб под арт-направление.

---
_Сверено с кодом: 2026-12-21_
