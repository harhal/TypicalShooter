# Генерация лута: шаблоны предметов

**Статус:** ✅ готово (влито в `main`): шаблоны, редкости, модификаторы, лут-таблицы, контейнеры,
UI редкости и подложки; тестовый лут в контейнере на `Lvl_FirstPerson`. Мультиплеер не проверен.

> Лут теперь бросается из ассетов предметов ([ItemUpgrades](ItemUpgrades.md) R29). Шаблоны `ULootItemTemplate` ниже относятся к
> старой энергосети и удаляются вместе с ней; уровни, редкости, таблицы и seed общие.

## Что это
Дизайнер описывает не конкретный предмет, а **шаблон** («какой бывает такой предмет»): тип в энергосети, возможные
формы выходов, диапазоны чисел, пул модификаторов, иконки и текст. Генератор по шаблону, **редкости** и **уровню**
бросает кубики и выдаёт обычный `FInventoryItemManifest`. Контейнер на уровне ссылается на **лут-таблицу** и при
старте наполняется случайными предметами. Чем выше уровень — тем больше числа; чем выше редкость — тем больше и
сильнее модификаторы (шаги порогов энергосети).

## Требования
Ассеты (все — `UPrimaryDataAsset`, лежат в `Content/Items/<LootTemplates|LootModifiers|Rarities|LootTables>/Common/Common/Common`):

- R1. **Шаблон предмета** (`ULootItemTemplate`) задаёт: жёсткий тип в энергосети (`EPowerItemType`) и его неслучайные
  поля (`AmmoType`, `Ability` приёмника); взвешенный список форм выходов (масок `OpenFaces`) и флаг случайного
  начального поворота; диапазоны чисел энергосети (источник: `Power`, `Capacity`, `CostPerUse`, `RechargeDelay`;
  приёмник: `RequiredPower`, `BaseStats`); взвешенный пул модификаторов; имя, шаблон описания и иконку для каждой
  редкости; список прочих фиксированных фрагментов, копируемых как есть.
- R2. **Диапазон** числа = `Min`/`Max` + флаг «масштабируется от уровня». Масштабируемое значение умножается на
  общий множитель уровня — кривую в настройках проекта (`ULootSettings`, Project Settings → Game → Loot);
  уровень ограничен 1…100; целые округляются, результат не меньше 0. Кривая по умолчанию линейная:
  ×1 на уровне 1, ×5.95 на уровне 100 (+5 % за уровень).
- R3. **Модификатор** (`ULootModifier`) = один шаг порога: тир (int), тег, диапазон `Threshold`, диапазоны бонусов
  характеристик (`StatBonuses`: характеристика + диапазон; до фичи [приёмников](ReceiverAbilities.md) — `AttackBonuses`), опциональный `CharacterEffect` GE (применяется с уровнем предмета), строка описания с
  плейсхолдерами. Даёт ровно один `FPowerThresholdEffect`. Предметам баз и апгрейдов модификатор вместо шага добавляет
  свойства, особенности, правила и вклады ([ItemUpgrades](ItemUpgrades.md) R30).
- R4. **Редкость** (`ULootRarity`): имя, цвет, массив слотов модификаторов `{Tier, Tag}`. Для каждого слота
  генератор выбирает из пула шаблона модификатор с тегом, совпадающим с тегом слота (иерархически, `MatchesTag`),
  и **тиром строго равным** тиру слота; выбор по весам пула, один модификатор не выпадает дважды на предмете.
  Нет кандидата — слот пропускается (Warning в лог; у шаблона с пустым пулом — молча: модификаторов у него не бывает). Шаги в итоговом `FPowerEffects_ItemFragment` отсортированы
  по `Threshold`.
- R5. **Лут-таблица** (`ULootTable`): диапазон количества предметов, взвешенный список шаблонов (повторы разрешены),
  список редкостей с весом-кривой от уровня. Бросок таблицы для уровня L даёт N манифестов.
- R6. Генерация детерминирована: всё случайное идёт через `FRandomStream`; одинаковые (ассеты, уровень, seed) →
  одинаковые манифесты.
- R7. **Текст**: имя берётся из шаблона; описание = `FText::Format` шаблона описания с выпавшими значениями
  (`{Power}`, `{Capacity}`, `{CostPerUse}`, `{RechargeDelay}`, `{RequiredPower}`, `{Level}`, `{Rarity}`), ниже —
  строки модификаторов (`{Threshold}`, `{Bonus}` …). Иконка — из шаблона по редкости. Всё попадает в обычный
  `FInfo_ItemFragment`.
- R8. Сгенерированный предмет несёт **фрагмент происхождения** (`FLootOrigin_ItemFragment`): шаблон, редкость,
  уровень, выпавшие модификаторы, seed. Ручные предметы его не имеют.
- R9. **Контейнер**: у `AItemsContainer` есть `LootTable`, `LootLevel` и `LootSeed` (0 = случайный). На сервере в
  `BeginPlay` после ручного `ItemsManifest` (он остаётся) кладутся предметы из броска таблицы, по той же гекс-спирали;
  не поместившиеся — Warning в лог. Без таблицы поведение прежнее.
- R10. **UI — редкость** (из фрагмента происхождения): в сетке — гексагон вокруг иконки цветом редкости; в инфо-панели —
  имя цветом редкости и строка с названием редкости и уровнем. У ручных предметов — как сейчас.
- R11. **UI — подложка**: ячейка предмета рисует **процедурную подложку с выходами** по маске `OpenFaces` с учётом
  `Rotation` (одинаковая для всех предметов с одинаковой схемой граней, отдельных текстур нет); иконка — поверх,
  по центру, не вращается. Относится ко всем предметам с `FPowerGrid_ItemFragment`, не только к сгенерированным.
  Подложка **заменяет** текущую отрисовку граней предмета в `InventoryGridPowerPaint.cpp` (связи, подписи мощности /
  обоймы и метки слотов остаются).

**Выдача по контейнерам** (запрос пользователя 2026-12-30, согласовано; сделано по плану ниже):
- R12. **Вид контейнера** — свой блюпринт контейнера: облик, название и своя лут-таблица (какие предметы и сколько).
  Первые виды: «Оружие», «Апгрейды», «Снаряжение» (щит, прыжок, додж, перерождение).
- R13. **Место определяет контейнер.** Биом задаёт для каждого места (`ELevelRewardPlace`: большая арена, малая, улучшенная награда,
  комната с наградой, босс) взвешенный список видов контейнера; один seed — один контейнер.
  Общая `LootTable` биома для наград больше не используется.
- R14. **У контейнера есть редкость и уровень.** Редкость, как и сейчас, приходит от места (большая арена, малая, головоломка,
  босс), уровень — от уровня забега. Все предметы внутри этой редкости и этого уровня. Список целей показывает название контейнера
  цветом редкости, саму редкость и уровень.
- R15. **Закрытые области.** База, слот которой у игрока закрыт, ему не выпадает; веса делят остальные. Апгрейды не отсекаются. Если
  в таблице вида не осталось ничего, игрок получает содержимое вида «Апгрейды» (запасной вид задан в настройках).
- R16. **Содержимое у каждого игрока своё**: каждый видит и забирает только свои предметы. Сервер бросает их при первом открытии этим
  игроком, по его открытым областям, из seed контейнера и номера игрока; повторное открытие ничего не меняет.
- R17. Предметы, разложенные вручную (`ItemsManifest`), механизмы и магазин остаются общими. Магазин предлагает базу, только если её
  область открыта хотя бы у одного игрока; у него своя таблица.
- R18. **Мусор** — семь видов: хром, кровь, кость, ихор, сера, неоплазменная батарейка, душа. Подмешивается к остальной
  добыче (`JunkCount` таблицы, 1–3 штуки); своего контейнера у мусора пока нет. У каждого вида свой вес. Хром заменяет лом, сплетни удаляются.
  Мусором платят в магазине, как раньше ([LevelStructures](LevelStructures.md) R7–R10); батарейка и душа
  тоже могут быть в цене (не в цене самих себя), и он по-прежнему их продаёт.
- R19. **Неоплазменная батарейка** — нынешняя батарея под новым именем: питает механизмы и, кроме того, имеет роль «Питание» —
  подключённая к базе, даёт ей питание (меньше, чем батарея-апгрейд `DA_Item_PowerCell`) и не расходуется.
- R20. **Стопки.** Мусор одного вида лежит в одной клетке стопкой до 13 штук (предел — в ассете предмета); батарейка и душа не
  складываются. Подобранный мусор сначала дополняет неполные стопки, остаток занимает свободные клетки. Перенос на стопку того же
  вида складывает, лишнее остаётся на месте; в клетке видно количество. Магазин берёт из стопки ровно цену, остаток остаётся.
  Деления стопки вручную пока нет.
- R21. **Жидкости в бутылках**: кровь и ихор — бутылка на иконке и в названии; одна штука — одна бутылка.

**Открытые вопросы по выдаче:** расходуется ли батарейка (R19).

**Вне рамок:** дроп с врагов и награды за волну (лут-таблица к этому готова, подключение — отдельная фича);
источник уровня из прогресса забега (пока свойство экземпляра контейнера); модификаторы, меняющие числа энергосети
(только шаги порога); случайный тип предмета; префиксы/суффиксы в имени; многоклеточные предметы; торговля/крафт;
проверка в мультиплеере (генерация только на сервере, предметы реплицируются как обычно).

**Открытые вопросы по R1–R11:** нет.

## План итераций
- [x] 1. `FLootIntRange` / `FLootFloatRange` + `ULootSettings` (кривая множителя) + бросок с масштабированием —
  тест: `TypicalShooter.Loot.Range.*`
- [x] 2. `ULootItemTemplate` (тип, фиксированные фрагменты, формы с весами, поворот) + `LootGenerator::Generate`
  + `FLootOrigin_ItemFragment`, детерминизм по seed — тест: `TypicalShooter.Loot.Generator.Shape`,
  `.Determinism`
- [x] 3. Числа энергосети источника / приёмника из диапазонов с уровнем — тест: `TypicalShooter.Loot.Generator.PowerParams`
- [x] 4. `ULootRarity` + `ULootModifier`: выбор по слотам (тег, тир строго, веса, без повторов, пропуск без
  кандидата) → `FPowerEffects_ItemFragment` — тест: `TypicalShooter.Loot.Modifiers.*`, `.Generator.Modifiers`
- [x] 4б. Уровень GE модификатора = уровень предмета: поле уровня в `FPowerThresholdEffect`, его учитывает
  `UPowerEffectsComponent` (затрагивает энергосеть, поэтому отдельный шаг) — тест: `TypicalShooter.PowerGrid.Effects.*`,
  `TypicalShooter.Loot.Generator.Modifiers`
- [x] 5. `FInfo_ItemFragment`: имя, описание с плейсхолдерами + строки модификаторов, иконка по редкости —
  тест: `TypicalShooter.Loot.Generator.Info`
- [x] 6. `ULootTable`: количество, шаблоны по весам, редкость по весам-кривым от уровня — тест:
  `TypicalShooter.Loot.Table.*`
- [x] 7. `AItemsContainer`: `LootTable` / `LootLevel` / `LootSeed`, заполнение после ручного манифеста — тест:
  `TypicalShooter.Loot.Container.Fill`
- [x] 8. UI: цвет редкости в сетке и инфо-панели — тест: `TypicalShooter.Loot.UI.Rarity*`
- [x] 9. UI: процедурная подложка с выходами + иконка по центру — тест: `TypicalShooter.Loot.UI.Underlay`
  (+ скриншот из `PowerGrid.Flow` для визуальной проверки)
- [x] 10. Контент: 2–3 редкости, несколько модификаторов, шаблоны источника / коннектора / приёмника, лут-таблица;
  подключить к одному контейнеру на `Lvl_FirstPerson` — ручная проверка в PIE + `TypicalShooter.Inventory.UIFlow`

Выдача по контейнерам, перед итерацией 23 [баз и апгрейдов](ItemUpgrades.md):
- [x] 11. Фильтр броска по открытым областям и запасная таблица (R15) — тест: `TypicalShooter.Loot.Table.ClosedAreas`,
  `.FallbackWhenAllIsClosed`, `TypicalShooter.Loot.Areas.*`, `TypicalShooter.Loot.Container.ClosedAreas`, `TypicalShooter.Loot.Content.FallbackFitsEveryone`
- [x] 12. Виды контейнеров, выбор вида местом и биомом, таблица магазина (R12, R13, R17) — тест:
  `TypicalShooter.LevelRooms.RewardContainers.*`, `TypicalShooter.LevelRooms.ShopSkipsClosedAreas`, `TypicalShooter.RunBiomes.BiomesValid`
- [x] 12a. Новые виды мусора, бутылки, батарейка с ролью «Питание» (R18, R19, R21) — тест: `TypicalShooter.Shop.Junk`,
  `.JunkBatteryAndSoul`, `.PriceRoll`, `TypicalShooter.Loot.Table.Junk`, `TypicalShooter.ItemBuild.Content.*`
- [x] 12b. Стопки: количество у предмета, складывание при подборе и переносе, оплата из стопки (R20) — тест: `TypicalShooter.Inventory.Stacks.*`, `TypicalShooter.Shop.PaidFromStack`
- [x] 12c. Количество в клетке сетки (R20); оплата из стопки сделана в 12b, цена с батарейкой и душой (R18) — в 12a — тест: `TypicalShooter.Inventory.UI.StackCount`
- 12d. Контейнер «Мусор» — пропущен по решению пользователя 2026-12-30, см. «Открытые задачи».
- [ ] 13. Редкость и уровень контейнера в списке целей (R14) — тест: `TypicalShooter.Loot.Container.Label`
- [ ] 14. Личное содержимое, бросок при первом открытии (R15, R16) — тест: `TypicalShooter.Loot.Container.Personal*`, PIE с клиентом

## Как устроено
Код — в `Source/TypicalShooter/Public|Private/Loot/`.
- [`LootRange.h`](../../Source/TypicalShooter/Public/Loot/LootRange.h): `FLootIntRange` / `FLootFloatRange`
  (`Min`, `Max`, `bScalesWithLevel`). `Roll(Stream, LevelMultiplier)` — равномерно в [Min, Max] (порядок границ не
  важен), при `bScalesWithLevel` умножается на множитель (целые округляются), не меньше 0. Все броски — через
  переданный `FRandomStream`.
- [`LootSettings.h`](../../Source/TypicalShooter/Public/Loot/LootSettings.h): `ULootSettings` (`UDeveloperSettings`,
  `DefaultGame.ini`): кривая `LevelMultiplier` (по умолчанию линейная ×1 → ×5.95), `DifficultyLevel::Clamp` (1…`MaxLevel` из Project Settings → Game → Difficulty Level),
  `GetLevelMultiplier(Level)` (пустая кривая = 1).
- [`WeightedRandom.h`](../../Source/TypicalShooter/Public/Random/WeightedRandom.h): `PickIndex` — выбор по весам
  (веса ≤ 0 не выигрывают), общий для форм, пулов и таблиц.
- [`LootItemTemplate.h`](../../Source/TypicalShooter/Public/Loot/LootItemTemplate.h): `ULootItemTemplate` —
  `ItemType`, `FaceShapes` (`FLootFaceShape`: маска + вес; пусто = все грани), `bRandomRotation`, `FixedFragments`,
  `Source` / `Receiver` (видны по `ItemType`), `ModifierPool` (`FLootModifierEntry`: модификатор + вес),
  `DisplayName`, `DescriptionFormat`, `IconsByRarity` + `DefaultIcon`.
- [`LootItemText.h`](../../Source/TypicalShooter/Public/Loot/LootItemText.h): `LootItemText::MakeInfo` собирает
  `FInfo_ItemFragment`: имя шаблона; описание = `DescriptionFormat` с `{Power}`, `{Capacity}`, `{CostPerUse}`,
  `{RechargeDelay}`, `{RequiredPower}`, `{Level}`, `{Rarity}` + по строке `DescriptionLine` на модификатор
  (`{Threshold}`, `{Bonus0}`, `{Bonus1}` …) в порядке порогов, через `\n`; дробные — до 2 знаков; иконка — по
  редкости, иначе `DefaultIcon`.
- [`LootModifier.h`](../../Source/TypicalShooter/Public/Loot/LootModifier.h): `ULootModifier` — `Tier`, `Tag`
  (`Loot.Modifier.*`, нативные теги в `LootTags.h`), диапазон `Threshold`, `AttackBonuses`, `CharacterEffect`,
  `DescriptionLine`; `Roll` → один `FPowerThresholdEffect`.
- [`LootRarity.h`](../../Source/TypicalShooter/Public/Loot/LootRarity.h): `ULootRarity` — `DisplayName`, `Color`,
  `Slots` (`FLootModifierSlot`: `Tier`, `Tag`; пустой тег = любой).
- [`LootModifierPicker.h`](../../Source/TypicalShooter/Public/Loot/LootModifierPicker.h): по слоту — кандидаты пула с
  тиром == тиру слота и тегом, совпадающим с тегом слота (`MatchesTag`, иерархически), ещё не взятые; выбор по весам.
  Нет кандидата — Warning `Loot: rarity ... has no modifier for slot`, слот пропускается; пустой пул — без
  предупреждения.
- [`LootPowerParams.h`](../../Source/TypicalShooter/Public/Loot/LootPowerParams.h): `FLootSourceParams` (диапазоны
  `Power`, `Capacity`, `CostPerUse`, `RechargeDelay`, фиксированный `AmmoType`), `FLootReceiverParams` (фиксированный
  `Ability`, диапазон `RequiredPower`, `BaseStats` из `FLootAttackStatRange`). Каждый `Roll` даёт готовые
  `FPowerSourceParams` / `FPowerReceiverParams`; коннектор оставляет их по умолчанию.
- [`LootGenerator.h`](../../Source/TypicalShooter/Public/Loot/LootGenerator.h): `LootGenerator::Generate(Template,
  {Level, Seed, Rarity})` → `FInventoryItemManifest` = фиксированные фрагменты + `FInfo_ItemFragment` +
  `FPowerGrid_ItemFragment` +
  `FPowerEffects_ItemFragment` (только если выпали модификаторы; шаги отсортированы по `Threshold`, у каждого
  `CharacterEffectLevel` = уровень предмета — с ним `UPowerEffectsComponent` применяет GE) + фрагмент
  происхождения. Весь рандом — из `FRandomStream(Seed)`. **Случайный поворот** применяется к самой маске
  (`HexFaces::RotateMask`), а не к `UInventoryItem::Rotation`: поворот — состояние экземпляра, в манифесте его нет.
- [`LootOriginFragment.h`](../../Source/TypicalShooter/Public/Loot/LootOriginFragment.h): `FLootOrigin_ItemFragment`
  — шаблон, уровень (после clamp), seed, редкость, модификаторы в порядке слотов.
- [`LootTable.h`](../../Source/TypicalShooter/Public/Loot/LootTable.h): `ULootTable` — `ItemCount` (диапазон, может
  масштабироваться от уровня), `Templates` (`FLootTemplateEntry`: шаблон + вес), `Rarities` (`FLootRarityEntry`:
  редкость + кривая веса от уровня; пустая кривая = вес 1; пустой список = предметы без редкости).
  `Roll(Level, Seed, ForcedRarity = -1)`: на каждый предмет — шаблон и редкость по весам, свой seed из потока таблицы →
  `Generate`; `ForcedRarity` ≥ 0 — все предметы получают `Rarities[ForcedRarity]` (зажато к последней; награды арен
  [уровня из комнат](LevelRooms.md)).
  Нет ни одного шаблона с весом — пустой результат.
- [`AItemsContainer`](../../Source/TypicalShooter/Public/ItemsContainer.h): `LootTable`, `LootLevel`, `LootSeed`
  (0 = случайный), `LootRarity` (-1 = по весам, иначе принудительная редкость). `BeginPlay` (сервер): `PlaceManifestItems` (ручные, как раньше), затем `PlaceLootItems` (бросок
  таблицы в первые свободные клетки). Лог: `placed N loot items from <таблица> (level L, seed S)`; переполнение —
  Warning `did not fit`.
- UI редкости: `IInventoryItem_Model::GetItemRarity` (`UInventoryItem` читает фрагмент происхождения) →
  `IInventoryItem_View::SetRarity` (`UI/InventoryItem/ItemRarityDisplay.h`): `SInventoryGridItem` — гексагон с иконкой цветом
  редкости (`GetFrameColor`), `SInventoryItemInfo` — имя цветом редкости + строка с её названием.
- Подложка с выходами: `SInventoryGrid::ApplyCells` (`InventoryGridUnderlay.cpp`; на `SetPowerGrid`, добавление и
  перенос предмета) передаёт в `SInventoryGridItem::SetUnderlay` грани клетки из `FPowerGridDisplay` (уже с поворотом)
  и `bPowered`. `SInventoryGridItem::OnPaint` рисует «спицы» из центра к каждой открытой грани
  (`PowerGridOverlay::GetFaceSpoke`, жёлтые / серые), под ними — рамка предмета с гексагоном редкости, поверх — иконка.
  Штрихи граней в `InventoryGridPowerPaint.cpp` убраны; связи, подписи и метки слотов рисуются как раньше.

## Настройка контента
- Project Settings → Game → Loot: кривая множителя уровня.
- Data Assets классов `LootItemTemplate`, `LootModifier`, `LootRarity`, `LootTable`.
- Экземпляр `BP_ItemsContainer` на уровне: категория Loot — `LootTable`, `LootLevel`, `LootSeed`.
- Тестовый контент в `Content/Items/...` (иконки — пиксельные `/Game/Items/Icons/Common/Common/Common`, цвета редкостей — шкала палитры, см. [HudStyle.md](HudStyle.md)):
  - модификаторы новых предметов — `DA_ItemMod_*`, список в [ItemUpgrades](ItemUpgrades.md);
  - редкости `DA_Rarity_Common` (серая, слот тир 1), `DA_Rarity_Rare` (синяя, 2 слота тир 1), `DA_Rarity_Epic`
    (фиолетовая, тир 2 + тир 1); теги слотов пустые: что подходит предмету, решает его собственный список;
  - модификаторы — бонусы характеристик персонажа (`DA_Mod_WeaponDamage_T1/T2`, `FireRate_T1`, `GrenadeRadius_T1`,
    `ShieldStrength_T1`, `Armor_T1`, `Crit_T2`, `Grenadier_T2`, `Bulwark_T2`), подробно — в
    [Приёмниках](ReceiverAbilities.md#настройка-контента);
  - шаблоны `DA_Loot_ParticleCore` (источник на `Ammo.Particle`, все грани или тройник), `DA_Loot_Conduit`
    (коннектор: прямой / изогнутый / угол / тройник, без модификаторов), `DA_Loot_Amplifier` (коннектор с пулом
    модификаторов), `DA_Loot_RifleReceiver` / `DA_Loot_GrenadeReceiver` / `DA_Loot_ShieldReceiver` (приёмники оружия,
    гранаты, щита со своими пулами и шансом проклятья 25 %);
  - таблица `DA_LootTable_TestCrate`: 3–5 предметов, Conduit 3 : Amplifier 2 : Core 1 : Rifle 1 : Grenade 1 : Shield 1; веса редкостей от
    уровня: Common 6→1, Rare 2→4, Epic 0.5→3.
- На `Lvl_FirstPerson` первый контейнер (3 ручных тестовых предмета) получил `DA_LootTable_TestCrate`, уровень 10,
  `LootSeed = 0`: при каждом запуске PIE в нём новые 3–5 случайных предметов.

## Тесты
- `TypicalShooter.Loot.Range.*` (`Private/Tests/LootRangeTest.cpp`, без мира): границы, масштабирование и округление,
  неотрицательность, детерминизм по seed, множитель уровня и clamp.
- `TypicalShooter.Loot.Random.PickWeighted`, `TypicalShooter.Loot.Generator.*` (`LootGeneratorTest.cpp`, общие
  хелперы — `LootTestFixture.h`): форма по весам и поворот, фиксированные фрагменты, детерминизм, происхождение.
- `TypicalShooter.Loot.Generator.PowerParams.*` (`LootPowerParamsTest.cpp`): числа источника / приёмника с уровнем,
  коннектор не трогает их.
- `TypicalShooter.Loot.Modifiers.*`, `TypicalShooter.Loot.Generator.Modifiers` (`LootModifiersTest.cpp`): тег / тир
  слота, без повторов, пропуск слота (пустой пул — без предупреждения), бросок шага, сортировка, происхождение.
- `TypicalShooter.Loot.Modifiers.*` новых предметов (`LootItemModifiersTest.cpp`): что добавлено, разброс и уровень, строки описания,
  проверка ассета; `TypicalShooter.Loot.Content.*` (`LootModifierContentTest.cpp`): каждой редкости хватает модификаторов, и они действуют.
- `TypicalShooter.Loot.Generator.Info.*` (`LootInfoTest.cpp`): плейсхолдеры, строки модификаторов, иконка по редкости.
- `TypicalShooter.Loot.Table.*` (`LootTableTest.cpp`): количество, детерминизм и seed на предмет, веса шаблонов,
  веса редкостей от уровня.
- `TypicalShooter.Loot.Container.*` (`LootContainerTest.cpp`, голый мир с `BeginPlay`): ручные + табличные предметы,
  детерминизм по seed, без таблицы, переполнение сетки, seed 0.
- `TypicalShooter.Loot.UI.Rarity*` (`LootRarityUITest.cpp`, презентеры + Slate без окна): модель, рамка в сетке,
  инфо-панель.
- `TypicalShooter.Loot.UI.Underlay.*` (`LootUnderlayTest.cpp`): геометрия спиц, сетка раздаёт грани виджетам
  (и снимает, и сразу выдаёт новым). Визуально — скриншот `TypicalShooter.PowerGrid.Flow` в рендерящем редакторе
  (`Saved/Screenshots/WindowsEditor/PowerGridFlow.png`; работает и из `UnrealEditor-Cmd` без `-NullRHI`).

## Ограничения и грабли
- В тестах держите сгенерированный манифест в локальной переменной: указатель на фрагмент временного манифеста
  висит (у хелперов `PowerGridOf` / `OriginOf` перегрузка для rvalue удалена).
- Не кладите `FInfo_ItemFragment` в `FixedFragments` шаблона: инфо генерируется, а `GetFragmentOfType` вернёт первый
  (фиксированный).

## Закрытые области (R15)
- `ULootTable::Roll(..., ClosedRoles)`: предмет, у которого все роли — закрытые слоты, получает вес 0. Если так отсеялось всё,
  предметы бросает `ULootSettings::FallbackTable` (`DA_LootTable_Upgrades`: батарея, радиатор, ракеты).
- `LootAreas::GetClosedRoles(World)`: роль закрыта, если закрыта у **всех** игроков; пока ни одного персонажа нет — по областям,
  открытым с начала забега. Контейнер спрашивает это в `BeginPlay`; личный бросок каждому игроку — итерация 14.
- Магазин бросает свой предмет с теми же закрытыми ролями в момент сборки уровня.

## Виды контейнеров (R12, R13)
- Вид — блюпринт-наследник `BP_ItemsContainer` со своими `DisplayName`, `LootTable` и цветом: `BP_Container_Weapons` (красный; 1–2:
  гаусс, гранатомёт), `BP_Container_Upgrades` (голубой; 3–5: батарея, радиатор, ракеты), `BP_Container_Gear` (фиолетовый; 1–2:
  щит, прыжок, додж, перерождение). Каждый добавляет 1–3 единицы мусора (R18).
- Места — ассет `ULevelRewardContainers` (`DA_RewardContainers_Common`, один на все биомы; биом может назвать свой): список
  «контейнер + вес» на каждое место. `PickContainer(место, seed контейнера)`. `IsDataValid`: на каждом месте есть контейнер с весом, у
  каждого — таблица.

| Место | Оружие | Апгрейды | Снаряжение |
|---|---|---|---|
| Большая арена | 1 | 3 | 1 |
| Малая арена, комната с наградой | 1 | 1 | 1 |
| Улучшенная награда, босс | 1 | — | 1 |

- Точка награды только ставит контейнер, который ей назвали; своего класса у неё нет.
- Новый вид: блюпринт-наследник, таблица, строка в `DA_RewardContainers_Common`.

## Виды мусора (R18, R19, R21)
- Список — `UGameItemSettings::Junk` (Project Settings → Game → Game Items): ассет, вес, редкий ли вид. По этим весам мусор и
  выпадает, и попадает в цены.

| Вид | Предмет | Вес | Редкий |
|---|---|---|---|
| Chrome | Chrome | 3 | |
| Blood | Bottle of Blood | 3 | |
| Bone | Bone | 3 | |
| Sulfur | Sulfur | 2 | |
| Ichor | Bottle of Ichor | 2 | |
| Battery | Neoplasmic Battery | 1 | да |
| Soul | Soul | 0.5 | да |

- Батарейка и душа — те же ассеты, что у механизмов (`DA_Item_Battery`, `DA_Item_Soul`): фрагмент питания механизма плюс теги
  «мусор» и своего вида. У батарейки есть и роль «Питание»: +50 питания базе, к которой подключена (у `DA_Item_PowerCell` +100), без расхода.
- Вид — тег предмета (`ItemTags`, `FTags_ItemFragment`): хром — `Item.Kind.Junk` и `Item.Kind.Chrome` ([ItemUpgrades](ItemUpgrades.md)
  R54a). Новый вид: тег в `ItemTags`, ассет с обоими тегами, имя в `UShopSettings::KindNames`, строка в списке с этим тегом.
- Предел стопки — `FStack_ItemFragment::MaxCount` в ассете предмета (13); у батарейки и души фрагмента нет. Как складывается —
  [Inventory](Inventory.md).

## Открытые задачи
- [ ] Отложено: контейнер «Мусор» в коридорах вне боёв, количество — от редкости контейнера, `JunkCount` в остальных таблицах — 0.
- [ ] Дроп с врагов через `ULootTable`. Награда за зачистку арены сделана ([LevelRooms](LevelRooms.md)).
- [x] Уровень лута из прогресса забега (`ALevelRoomsBuilder::GetLootLevel`) — [Run](Run.md).

---
_Сверено с кодом: 2026-12-31 (модификаторы), 2026-12-30 (таблицы, генератор), 2026-12-07; открытые задачи — 2026-12-16_
