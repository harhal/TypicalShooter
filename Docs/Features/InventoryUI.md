# Экран инвентаря и UI сетки

**Статус:** ✅ Экран открывается, предметы переносятся мышью (drag & drop) и геймпадом/клавиатурой (курсор),
внутри сетки и между инвентарём игрока и контейнером; Take / Take All есть на кнопках и клавишах.
Покрыто тестами, включая PIE-сценарий с геймпадом.

## Что это
Экран с сеткой инвентаря игрока, сеткой открытого контейнера и панелью описания предмета.

## Управление
| Действие | Клавиатура / мышь | Геймпад |
|---|---|---|
| Открыть/закрыть инвентарь | Tab | View (Back) |
| Взаимодействие (контейнер открывает инвентарь + контейнер; повторно — закрывает оба) | E | X |
| Перенести предмет | drag & drop мышью | A — взять предмет под курсором, A на другой клетке — положить (занято → обмен) |
| Двигать курсор | стрелки | D-pad / левый стик (удержание — автоповтор) |
| Подтвердить | Enter | A |
| Отменить выбор / закрыть инвентарь (если ничего не выбрано) | — | B |
| Переключить сетку (игрок ↔ контейнер) | стрелка за край сетки | LB / RB, D-pad / стик за край сетки |
| Забрать предмет из контейнера | R (или кнопка Take) | X |
| Забрать всё | F (или кнопка Take All) | Y |
| Повернуть предмет на 60° по часовой (под курсором / выбранный, иначе под мышью) | Q | RT |
| Экран переназначения клавиш (открыть / закрыть) | F1 (или кнопка Close) | — |

Поверх предметов сетка рисует энергосеть: открытые грани, соединения, мощность (у приёмника «подано/нужно», у
источника с боеприпасами — обойма), у персонажа — метки слотов WPN / GRN / SHD. Инфо-панель под описанием показывает
тип предмета в сети, мощность и ступени эффектов (достигнутые выделены) — см. [энергосеть](ItemPowerGrid.md).

- Клавиши экрана инвентаря работают только пока он открыт и имеют приоритет над игровыми (A не прыгает, стик
  не двигает персонажа). Мышь и WASD при открытом инвентаре работают как раньше.
- Курсор «вверх/вниз» на гексах с острой вершиной идёт зигзагом между двумя верхними/нижними соседями,
  удерживая колонку. У каждой сетки курсор помнит свою клетку.
- Курсор виден с первого нажатия навигации и скрывается, когда мышь наводится на предметы. Пока курсор активен,
  панель описания показывает предмет под ним; «забрать» (R/X) берёт предмет под курсором, иначе выбранный.
- Esc в PIE завершает сессию — для UI не использовать.

## Доработки после прогона 2026-12-09 (ветка `feature/todo-medium-fixes`)
- R-I1. **Ввод в ассетах**: действия и контексты, которые сейчас собираются в коде (инвентарь, выбор цели, атаки,
  перезарядка), — ассеты `IA_*` / `IMC_*`, генерируемые коммандлетом; поведение и клавиши прежние.
- R-I2. **Переназначение клавиш**: действия — Player Mappable Keys (Enhanced Input User Settings), раскладка
  сохраняется в профиле; простой экран: список действий, «нажми клавишу», сброс.

- [x] I1. Генерация ассетов ввода и переход контроллера / атак на них — тест: `TypicalShooter.Input.Assets` + `Inventory.UIFlow`
- [x] I2. Player Mappable Keys + сохранение — тест: `TypicalShooter.Input.Rebind`
- [x] I3. Экран переназначения — тест: `TypicalShooter.Input.RebindScreen`

## Как устроено
### Поток экрана
Всё в `ATypicalShooterPlayerController` (локально на клиенте):
- `OpenInventory` / `CloseInventory`: режим ввода (`GameAndUI` + курсор мыши / `GameOnly`), добавление/удаление
  контекста ввода инвентаря, BP-события `OnInventoryOpened/Closed` (показ `HUD.InventoryScreen`).
- `PrimaryInteract` у контейнера открывает инвентарь и контейнер (`OnItemsContainerOpened` показывает
  `HUD.BP_ContainerGrid`; её сетка с `bShowOpenedContainer` берёт контейнер из делегата контроллера
  `GetOpenedItemsContainerChangedDelegate` — любой класс `AItemsContainer`, в т. ч. предложения магазина);
  выход из радиуса закрывает только контейнер ([Interaction.md](Interaction.md)).
- После каждого открытия/закрытия контроллер сообщает подсистеме UI список навигируемых сеток
  (`UpdateNavigableContainers`: инвентарь пешки, затем контейнер).
- Лог: `LogTypicalShooter: Opened/Closed inventory|items container`.

### Ввод геймпада/клавиатуры
- Действия и контексты Enhanced Input — **ассеты** в `/Game/Input/Generated` (I1): таблица
  [`GameInput`](../../Source/TypicalShooter/Public/Input/GameInputDefinitions.h) (действия с типом значения и именем для
  экрана переназначения, контексты `IMC_Gamepad` / `IMC_Inventory` / `IMC_Attack` с клавишами и модификаторами
  Negate / Swizzle) → коммандлет `-run=ApplyInputContent` пишет `IA_*` / `IMC_*` (шаблонные `IA_ToggleInventory` /
  `IA_Interact` только используются). Контроллер (`CreateInventoryInput`) и `UAttackInputComponent` загружают ассеты
  (`GameInput::LoadContext` / `LoadAction`): `GamepadIMC` (всегда, приоритет 0: View, X, выбор цели) и `InventoryIMC`
  (пока открыт инвентарь, приоритет `InventoryIMCPriority` = 1). Клавиатурные Tab/E — в ассете `IMC_Default`. После
  правки таблицы — перезапустить коммандлет.
- **Переназначение** (I2): включены Enhanced Input User Settings (`bEnableUserSettings` в `DefaultInput.ini`). Простые
  действия таблицы с `bPlayerMappable` (огонь, граната, щит, спринт, перезарядка; в инвентаре — выбор, взять, взять всё,
  поворот) получают в ассете `UPlayerMappableKeySettings` (имя = имя ассета без `IA_`, название и группа для экрана).
  Оси (курсор, смена сетки, выбор цели) и шаблонные Tab / E не переназначаются. Контроллер регистрирует все контексты в
  настройках (`GameInputBindings::RegisterContexts`), так что ключи игрока действуют и в контексте инвентаря.
  [`GameInputBindings`](../../Source/TypicalShooter/Public/Input/GameInputBindings.h): `GetKeyboardBindings` (действие,
  текущая и стандартная клавиша клавиатуры / мыши), `Rebind` (слот клавиатуры = порядковый номер первой
  не-геймпадной клавиши действия в таблице, `GameInput::GetKeyboardSlot`; принимает только клавиши / кнопки мыши,
  `CanBindKey`; сохраняет), `ResetAll`. Раскладка сохраняется в слот сохранения локального игрока (`SaveSettings`) и
  загружается при создании подсистемы. Переназначается только клавиатура / мышь; геймпад — по умолчанию.
- **Экран переназначения** (I3): F1 (`IA_KeyBindings` в `IMC_Gamepad`) → `ATypicalShooterPlayerController::ToggleKeyBindings`
  (`TypicalShooterPlayerControllerKeyBindings.cpp`): Slate-панель
  [`SKeyBindingsPanel`](../../Source/TypicalShooter/Public/UI/Slate/KeyBindingsPanel.h) по центру вьюпорта игрока
  (`AddViewportWidgetForPlayer`), игра + UI с курсором и фокусом на панели. Строки по группам (Combat, Inventory):
  название + кнопка с клавишей; клик → «PRESS A KEY...», следующая клавиша или кнопка мыши (перехват в preview-событиях,
  раньше кнопок) уходит в `GameInputBindings::Rebind`; Esc отменяет, геймпад и оси игнорируются. RESET — `ResetAll`,
  CLOSE / F1 — закрыть (не слушая, панель пропускает клавиши в игру). Пока экран открыт, атаки игнорируются
  (`IsGameInputBlocked` = инвентарь или экран), а закрытие инвентаря под ним не убирает курсор. Повторы клавиш между
  действиями разрешены (как R у перезарядки и «взять»).
- Логика курсора — в [`UInventoryUISubsystem`](../../Source/TypicalShooter/Public/UI/InventoryUISubsystem.h)
  (`MoveCursor`, `SwitchCursorContainer`, `ConfirmAtCursor`, `CancelSelection`, `GetFocusedItem`); сетки в
  `SetNavigableContainers` идут слева направо, как на экране (контроллер: контейнер, потом инвентарь пешки), и шаг
  влево / вправо за край сетки (`CrossIntoNeighbor`) переводит курсор в соседнюю сетку — на её ближний край, в тот же ряд
  (или ближайший, если сетка меньше);
  перенос идёт тем же путём, что и drag & drop: `RequestTransferItem` модели источника.

### Архитектура UI (MVP)
```
Model (интерфейсы)                Presenter (UObject)              View (Slate)
IItemsContainer_Model  ──делегаты──▶ UItemsContainer_Presenter ──▶ SInventoryGrid (IItemsContainer_View)
  UInventoryComponent / AItemsContainer      │ создаёт по предмету            на SHhGridPanel
IInventoryItem_Model                  UInventoryItem_Presenter ──▶ SInventoryGridItem / SInventoryItemInfo
  UInventoryItem
```
- `UItemsContainer_Presenter::CreatePresenter(Model)` → `UInventoryGridWidget::AssignPresenter`, либо
  `UInventoryGridWidget::bShowOwningPawnInventory` (сетка следует за инвентарём пешки).
- `SInventoryGrid` рисует фоновые клетки и круглую подсветку (приоритет: цель drop → выбранный → курсор → наведение
  мыши), сам обрабатывает мышь: hover, click, drag & drop (`FInventoryItemDragDropOp`).
- Hover / выбор / курсор общие для всех сеток через `UInventoryUISubsystem` (local player subsystem);
  `UInventoryGridWidget::SyncSelection` переносит их на Slate-сетку.
- `UInventoryItemInfoWidget` (в `BP_ItemInfo`) показывает отображаемый предмет.
- Редкость ([LootGeneration.md](LootGeneration.md), R10): `IInventoryItem_Model::GetItemRarity` (у `UInventoryItem` —
  из `FLootOrigin_ItemFragment`) → `IInventoryItem_View::SetRarity`. `SInventoryGridItem` рисует гекс-рамку цветом
  редкости; `SInventoryItemInfo` красит имя и показывает строку с названием редкости. Без редкости — как раньше.
- Сетка контейнера: `BP_ContainerGrid.InventoryGridWidget_237` с `bShowOpenedContainer` (сама создаёт презентер
  открытого контейнера; `BP_HUD.SetContainer` остался, но контроллер его больше не вызывает). Кнопки Take / Take All в
  `BP_ContainerGrid`.
- Инфо-панель фиксированной ширины (`UInventoryItemInfoWidget::InfoWidth` = 320): имя и описание переносятся по ней
  (`WrapTextAt`), панель не растёт и не обрезается (тест `TypicalShooter.HudStyle.ItemInfoWraps`).

Код: [`Source/TypicalShooter/Public/UI/`](../../Source/TypicalShooter/Public/UI/),
[`TypicalShooterPlayerController`](../../Source/TypicalShooter/TypicalShooterPlayerController.h). Контент: `Content/Inventory`.

## Тесты
- `TypicalShooter.Input.Assets` (`InputAssetsTest.cpp`, I1) — каждое действие и контекст таблицы `GameInput` есть ассетом,
  тип значения совпадает, у переназначаемых — настройки Player Mappable Keys (имя, название), контексты дают ровно
  клавиши / действия / модификаторы таблицы в том же порядке.
- `TypicalShooter.Input.BindableKeys` (`InputRebindTest.cpp`, I2) — какие клавиши принимает переназначение, слот и
  стандартная клавиша клавиатуры по таблице.
- `TypicalShooter.Input.RebindScreen` (`InputRebindScreenTest.cpp`, I3) — панель без окна с фейковыми привязками: строки и
  клавиши, ожидание клавиши, геймпад проглатывается без привязки, Esc отменяет, T и кнопка мыши привязываются, сброс,
  без ожидания клавиши проходят мимо.
- `TypicalShooter.Input.RebindScreenFlow` (PIE, I3) — F1 открывает экран (курсор, атаки блокированы), клавиша на
  ожидающей строке переназначает перезарядку по-настоящему, сброс, F1 закрывает. В рендерящем редакторе сохраняет
  `Saved/Screenshots/WindowsEditor/InputRebindScreen.png`.
- `TypicalShooter.Input.Rebind` (PIE, I2) — перезарядка R → T: в раскладке T вместо R, геймпадная клавиша осталась,
  «взять» в инвентаре осталась на R, T сохранена в слоте; отказ для геймпадной клавиши и неназначаемого действия;
  сброс возвращает R (и в сохранении). Тест оставляет сохранёнными стандартные клавиши.
- `TypicalShooter.Inventory.UI.*` — презентер + Slate-сетка без окна: hover/click, drag & drop внутри и между
  сетками (ниже слоя событий Slate), панель описания, подсистема выбора.
- `TypicalShooter.Inventory.UI.Cursor.*` — навигация по гексам (зигзаг, края, диагонали), переключение сеток,
  переход за край в соседнюю сетку (`CrossGridEdges`: тот же ряд, ближний край, меньшая сетка — ближайший ряд, за
  крайней сеткой и вверх / вниз — не уходит),
  A: выбор / перенос / обмен / между инвентарями, B, подсветка курсора
  ([InventoryCursorTest.cpp](../../Source/TypicalShooter/Private/Tests/InventoryCursorTest.cpp)).
- `TypicalShooter.Inventory.UIFlow` (PIE, [InventoryUIFlowTest.cpp](../../Source/TypicalShooter/Private/Tests/InventoryUIFlowTest.cpp)):
  клавиши подаются через `UGameViewportClient::InputKey` (Enhanced Input проверяется, фокус ОС → Slate — нет).
  Tab, E у контейнера, перенос, Take / Take All, отказ сервера для дальнего контейнера; геймпад: X, D-pad
  (курсор рисуется в сетке), A (выбор и перенос в контейнер, без прыжка), Q / RT (поворот, переносится с предметом;
  отказ для дальнего контейнера), RB, Y, B, View; движение и прыжок.

## Ограничения и грабли
- Синтетический ввод ОС (SendKeys / keybd_event) до игрового вьюпорта редактора не доходит.
- Настоящий drag мышью проверен только ниже слоя событий Slate; клавиши R/F/Enter/стрелки автотестом не
  нажимаются (те же действия, что и у геймпада).
- Коммандлет `ApplyInputContent` пересоздаёт модификаторы контекстов и пересохраняет их при каждом запуске — если
  таблица контекста не менялась, откатить.
- Переназначается только клавиатура / мышь; оси (курсор, смена сетки, выбор цели) и шаблонные Tab / E — нет.

## Открытые задачи
- [ ] Переназначение геймпада; переназначение осей и Tab / E.
- [ ] Предупреждать о клавише, уже занятой другим действием той же группы.
- [ ] Подсказки кнопок геймпада на экране.

---
_Сверено с кодом: 2026-12-09_
