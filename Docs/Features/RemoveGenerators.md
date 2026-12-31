# Удаление генераторов контента

**Статус:** ✅ готово, влито в `main` (2026-12-21).

## Что это
Всё, что создавали генераторы (команды `-run=Apply*Content`, `BuildEnemyStateTree`, `ImportHudAssets`, скрипты
`SourceArt/`), дальше правится руками в редакторе. Генераторы были заготовкой: повторный запуск затёр бы ручную работу, а
код и тесты, считающие свои таблицы правдой, разошлись бы с ассетами. Поэтому генераторы удаляются, а правдой становятся
ассеты.

## Требования
- R1. В проекте нет команд и скриптов, создающих или переписывающих ассеты: удалены `ApplyEnemyContent`,
  `BuildEnemyStateTree`, `ApplyGameLoopContent`, `ApplyInputContent`, `ApplyLevelGenContent`, `ApplyPowerSourcesContent`,
  `ApplyBiomesContent`, `ApplyInventoryScreen`, `ImportHudAssets`, код, нужный только им (каталоги контента, шаги
  импорта), и скрипты `SourceArt/ContentLayout/`, `SourceArt/UI/*.ps1`.
- R2. Остаются инструменты, которые не пишут контент сами: `ValidateLevelTiles` (проверка), `SourceArt/PackSubset/`
  (отбор части пака в git), Create Prefab в окне тайла (ручная работа).
- R3. Тесты проверяют сами ассеты (их свойства и связи), а не совпадение с таблицей в коде: дерево `ST_Enemy`
  компилируется и содержит нужные состояния, у каждого стиля есть набор тайлов, у арены — энкаунтер и т. п. Тесты, которым
  каталог служил готовыми данными, получают свои тестовые данные.
- R4. Ввод читается из ассетов: подсказки клавиш, переназначение и атаки берут действия и клавиши из `IA_*` / `IMC_*`;
  клавиша, поменянная в ассете, видна в подсказке.
- R5. Игра не собирает предметы в коде: батарея и душа магазина и механизмов, стартовые предметы персонажа — ассеты
  (правятся в редакторе); готовые предметы для тестов — в тестовых фикстурах.
- R6. Документация (CLAUDE.md, доки фич) не говорит «сгенерировано, руками не править» и «перезапусти генератор»; правило
  раскладки остаётся в `Docs/ContentLayout.md` без кода `ContentLayout`.
- R7 (аудит тестов, 2026-12-21). Тесты не прячутся (имена — листья), проходят под `-NullRHI` (UI по событиям), берут
  клавиши из ассетов ввода и играют на своей карте `Lvl_TestSandbox`; код называет понятия словами дизайна (нет `Secret`,
  нет мёртвого `Normal`). Правила записаны в `Docs/Testing.md` и `Docs/Conventions.md`.

**Вне рамок:** перенос оставшихся команд в модуль `TypicalShooterEditor`; наполнение серых заготовок.

## План итераций
- [x] 1. Удалить `ApplyInventoryScreen` и разовые скрипты переноса — тест: весь набор
- [x] 2. Тесты поведения врагов на ассете `ST_Enemy`, удалить `BuildEnemyStateTree` — тест: `TypicalShooter.Enemies.Behavior.*`
- [x] 3. Контентные тесты на ассетах, удалить генераторы уровней / биомов / врагов / лобби / источников, каталоги, код
  `ContentLayout` — тест: `TypicalShooter.RunBiomes.*`, `LevelCores.*`, `Enemies.Types.*`
- [x] 4. Удалить `ImportHudAssets`, его шаги и скрипты текстур — тест: `TypicalShooter.HudStyle.*`
- [x] 5. Ввод из ассетов, удалить `ApplyInputContent` и таблицу клавиш — тест: `TypicalShooter.Input.*`
- [x] 6. Батарея, душа, хлам, стартовые предметы — ассеты; `PowerSourceItems` / `DefaultLoadout` / `ItemIcons` удалены —
  тест: `TypicalShooter.PowerSources.Content.*` (удалены 2026-12-31), `HudStyle.ItemIcons`, `Shop.*`
- [x] 7. Скрытый тест `DestructibleWall` запущен, сторож имён `Tests.NamesAreLeaves`, правила вместо точных значений
  (`TileStates.Content`), `MakeSolid` — в фикстуру, `ActivateReward` вместо скрывающего `Activate` — тест: весь набор
- [x] 8. Список взаимодействия по событиям, а не опросом в `NativeTick` (проходит под `-NullRHI`) — тест:
  `TypicalShooter.Interaction.*`, `HudStyle.Flow`
- [x] 9. Убрать `ELevelRoomKind::Normal`, `Secret` → `RewardRoom` / `RewardRoomWall` с редиректами — тест:
  `TypicalShooter.LevelRooms.*`, `LevelRooms.TallOnlyBigArenas`
- [x] 10. Flow-тесты берут клавиши из ассетов (`Tests/InputTestKeys.h`, `GameInput::FindKeyInAnyContext`), PIE-тесты —
  свою карту `Lvl_TestSandbox` (`Tests/TestMaps.h`) — тест: весь набор, `Tests.SandboxMapContent`
- [x] 11. Документация: `Docs/Testing.md`, `Docs/Conventions.md`, CLAUDE.md, скилл `feature-workflow`, заметка в доках фич

## Как устроено
- Деревья `ST_Enemy_*` правятся в редакторе StateTree; тесты поведения берут сам ассет (`EnemiesTest::LoadBehavior`),
  `Enemies.Behavior.TreeCompiles` — что дерево готово к запуску и содержит состояния ролей и укрытий.
- Контент забега проверяется по самим ассетам (`Tests/RunContentTestFixture.h`: `DA_Run_Default` → биомы → стили комнат):
  `RunBiomes.BiomesValid` (иконка, лут, тема в области биома, нужные стили, валидация), `RunBiomes.StyleAssets` (свой
  набор тайлов, свои тайлы / префабы / слот-объекты в области стиля = путь после `<Домен>/<Тип>`, что нужно виду комнаты),
  `RunBiomes.MainRun` (уровни растут, у каждого макет и биомы), `LevelCores.RunCores`
  (ядра стилей забега проходят валидацию, слоты триггеров — ровно на ядрах арен), `GameLoop.Run.FirstLevelTierOne`
  (первый уровень — биомы яруса 1). Пути типов врагов — `Tests/EnemyTypesTestContent.h`.
- Удалены: генераторы уровней / тайлов / головоломок / забега / биомов / врагов / лобби / источников, каталоги
  `RunBiomeCatalogue`, `BiomeContent`, `EnemyTypesContent`, `LevelGreyCores::GetCatalogue`, код `ContentLayout` и его
  тесты, тесты каталога `RunBiomes.Catalogue` / `LevelPools`.
- Шрифт, текстуры HUD и иконки предметов — обычные ассеты, правятся в редакторе; `SourceArt/` хранит только исходники
  (PNG, TTF). `HudStyle.ItemIcons` проверяет, что иконки чёткие и что у стартовых предметов, ассетов `DA_Item_*`,
  шаблонов лута (все `ULootItemTemplate` в `/Game/Items/LootTemplates`) и контейнеров тестовой карты они есть. Удалены `ImportHudAssets`, `HudItemIconsStep`, `HudTextureImport`, `HudWidgetRestyle`, скрипты
  `Generate-HudTextures.ps1` / `Generate-ItemIcons.ps1`.
- Ввод: `GameInput` знает только контексты, которые добавляет код, и имена привязываемых действий; клавиши, слоты
  переназначения, названия и группы читаются из `IA_*` / `IMC_*` (`Input.KeysFromAssets`); `Input.Assets` проверяет правила
  ассетов вместо сравнения с таблицей. Удалены таблица, `ApplyInputContent`, `HudAssetPackages`.
- Предметы: игра не собирает их в коде. Батарея, душа и хлам — `UItemDefinition` (`DA_Item_*` в
  `/Game/Items/Definitions/Common/Common/Common`), найденные через `UGameItemSettings` (Project Settings → Game → Game
  Items; `GameItems::MakeBattery / MakeSoul / MakeJunk / PickJunk`); стартовый набор — `BP_FirstPersonCharacter.StartingItems`
  (`FStartingInventoryItem` в `PowerGrid/StartingInventoryItem.h`, значения по умолчанию в C++ нет). Тесты берут набор из
  блупринта (`Tests/StartingItemsTestContent.h`); `PowerSources.Content.*` (удалён 2026-12-31 вместе с энергосетью) проверял правила (один источник, на боли;
  у оружия магазин; батарея / душа / каждый вид хлама есть, с именем и иконкой). Удалены `PowerSourceItems`,
  `DefaultLoadout`, `JunkItems::Make`, `ItemIcons`.

## Тесты
Весь набор `TypicalShooter.` + `HarhalHexagonalGrid.` после каждой итерации.

## Ограничения и грабли
- Блупринт хранит только отличия от родителя: если свойство блупринта совпадало с C++-значением по умолчанию (как
  `BP_FirstPersonCharacter.StartingItems`), то при удалении этого значения из конструктора блупринт его потеряет.
  Сначала сохранить значение в ассете явно.

## Открытые задачи
- [ ] Перенести `ValidateLevelTiles` и окна редактора тайлов целиком в `TypicalShooterEditor`.

---
_Сверено с кодом: 2026-12-21; имена тестов — 2026-12-31_
