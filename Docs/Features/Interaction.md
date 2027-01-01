# Взаимодействие (E / геймпад X)

**Статус:** ✅ Работает для контейнеров предметов: список целей в HUD, лучшая цель выбирается сама, контур выбранной цели.

## Что это
Игрок жмёт **E** (на геймпаде **X**) рядом с интерактивным объектом — объект реагирует (сейчас единственный случай —
открыть контейнер).

В левой нижней части HUD — список интерактивных объектов в радиусе досягаемости, упорядоченный по
«удобству» относительно камеры; E / X взаимодействует с первым (выбранным) объектом, который подсвечивается в мире.
Чтобы выбрать другой, игрок смотрит на него.

## Требования
- R1. Кандидаты = акторы из overlap `UInteractionComponent`, реализующие `IPlayerInteractive` (кроме владельца).
- R2. Порядок: по возрастанию оценки `DistanceWeight * (Dist / TraceDistance) + AngleWeight * (Angle / 180°)`, где
  `Dist` — расстояние от камеры до актора, `Angle` — угол между направлением камеры и направлением на актор. Веса
  настраиваются на компоненте. Равные оценки — стабильный порядок.
- R3. Выбор: выбран первый в списке, и выбор следует за пересортировкой. **Перебора клавишами пока нет** (2026-12-28):
  объекты плотно не стоят, а колесо и D-pad отданы [оружию](ItemUpgrades.md) (R16). В коде шаг выбора остался
  (`StepSelection`): он закрепляет выбор за актором, пока тот в списке, и упирается в концы.
- R4. **E / X** взаимодействует с выбранным актором (раньше — с ближайшим к пешке). Остальная логика
  `PrimaryInteract` (повторное E закрывает контейнер, уход из радиуса) не меняется.
- R5. Строка списка: имя объекта (`IPlayerInteractive::GetInteractionName`, контейнер — настраиваемое имя),
  у выбранной строки — подсказка клавиши (`BP_KeyHint`: E на клавиатуре/мыши, X на геймпаде — по последнему
  использованному устройству).
- R6. Список — «барабан» из `VisibleSlots` слотов (по умолчанию 5). Выбранная строка всегда стоит в фиксированном
  слоте `SelectedSlot` (по умолчанию центральный, 2); при смене выбора строки сдвигаются относительно него
  (плавно за `ScrollAnimTime`, 0 = мгновенно). Слоты, на которые не приходится элемент списка (выше первого /
  ниже последнего), пусты.
- R6a. Крайние слоты (верхний и нижний) полупрозрачные (`EdgeSlotOpacity`) — намёк, что за ними могут быть ещё
  строки. Если список кончается раньше крайнего слота, полупрозрачной строки с этой стороны нет (слот пуст).
- R7. Виджет скрыт, когда список пуст и когда открыт экран, закрывающий игру (инвентарь, экран станции лобби, меню
  паузы — `ATypicalShooterPlayerController::IsScreenOpen`, [GameLoop](GameLoop.md)).
- R8. Выбранный актор подсвечивается в мире (custom depth stencil + post-process контур); подсветка снимается при
  смене выбора, выпадении из списка и открытии инвентаря.
- R9. Всё клиентское (локальный UI); серверная проверка доступа к контейнеру (`InventoryAccess::IsAllowed`) не меняется.
- R12. Объект может добавить к имени подробность и свой цвет строки (`IPlayerInteractive::GetInteractionDetail`): так контейнер
  показывает редкость и уровень. Выбранную строку тогда отличают место в списке и подсказка клавиши.
- R10. В каждой строке перед именем — что сделает E: «OPEN · Container», «TRADE · …» (предложение магазина), «PRESS · …»
  (кнопка головоломки), «POWER · …» (механизм), «ENTER · …» (выход). Тип без действия (`None`) — только имя.

**Вне рамок:** новые типы взаимодействия, взаимодействие мышью по строке, ребайнд клавиш, мультиплеерная проверка.

- R11. Пока в руках что-то есть, в списке только то, куда это можно вставить, с действием «INSERT»; то, из чего нечего взять, пустым рукам не предлагается
  ([NeoPlasma](NeoPlasma.md) R16). Проверяет `UHandsComponent::CanUse`, на сервере тоже — тест: `NeoPlasma.Container.TakenAndPutIn`.

**Открытые вопросы:** нет (тип действия в строке — R10, 2026-12-09).

## План итераций
- [x] 1. Чистая функция сортировки кандидатов (`InteractionCandidates::Sort`, оценка R2) —
  тест: `TypicalShooter.Interaction.Sort`
- [x] 2. Модель выбора (`FInteractionSelection`: следование за первым, ручной шаг с упором в концы, закрепление за актором,
  сброс при выпадении) — тест: `TypicalShooter.Interaction.Selection`
- [x] 3. `UInteractionComponent` строит отсортированный список от камеры и хранит выбор; делегат изменения
  списка/выбора; `PrimaryInteract` берёт выбранного — тест: `TypicalShooter.Interaction.Component` (голый мир)
- [x] 4. `IPlayerInteractive::GetInteractionName` + имя у `AItemsContainer` — тест: `TypicalShooter.Interaction.Name`
- [x] 5. Ввод: колесо мыши и D-pad → шаг выбора; снят 2026-12-28 (R3) — тест: `TypicalShooter.Interaction.Flow` (PIE)
- [x] 6. Раскладка барабана — чистая функция (`InteractionListLayout`: индекс элемента и прозрачность для каждого
  слота по списку и выбору, R6 / R6a) — тест: `TypicalShooter.Interaction.ListLayout`
- [x] 7. C++ виджет списка `UInteractionListWidget` (слоты по раскладке, мгновенный сдвиг, скрытие при пустом списке /
  открытом инвентаре); `BP_InteractionHint` переводится на него, строки — `BP_InteractionItem` + `BP_KeyHint` —
  тест: `TypicalShooter.Interaction.ListWidget` + ручная проверка в PIE
- [x] 7b. Подсказка клавиши по последнему устройству (E / X, R5) — тест: чистая функция выбора подписи + ручная проверка
- [x] 8. Плавный сдвиг строк (`ScrollAnimTime`) — тест: `TypicalShooter.Interaction.ListScroll` + ручная проверка
- [x] 9. Подсветка выбранного актора (custom depth stencil в C++, post-process материал контура в контенте) —
  тест: `TypicalShooter.Interaction.Highlight` (stencil) + ручная проверка
- [x] 10. Тип действия в строке: новые `EInteractionType`, у каждого интерактивного свой, подпись строки (R10) — тест:
  `TypicalShooter.Interaction.ActionLabel`; `ListWidget` сверяет строки с подписью

## Как устроено
- [`UInteractionComponent`](../../Source/TypicalShooter/Public/InteractionComponent.h) на
  `ATypicalShooterCharacter`: каждый тик запускает асинхронный sphere overlap (`TraceDistance` задан в `BP_FirstPersonCharacter`)
  по каналу `ECC_GameTraceChannel2` («PlayerInteraction») и хранит список акторов в радиусе (кроме владельца).
  По результату каждого overlap (`RefreshCandidates`) строит **кандидатов**: акторы с `IPlayerInteractive`,
  упорядоченные от точки зрения (камера `PlayerCameraManager` владельца-игрока, иначе `GetActorEyesViewPoint`)
  по [`InteractionCandidates`](../../Source/TypicalShooter/Public/Interaction/InteractionCandidates.h) (R2: `Score` =
  `DistanceWeight` × расстояние / `TraceDistance` + `AngleWeight` × угол от взгляда / 180°, `SortOrder` стабилен).
  Выбор — [`TInteractionSelection`](../../Source/TypicalShooter/Public/Interaction/InteractionSelection.h) (R3):
  следует за первым, `StepSelection` упирается в концы и закрепляет выбор за актором, закрепление снимается, когда
  актор выпал из списка. `GetCandidates` / `GetSelectedIndex` / `GetSelectedCandidate`;
  `GetCandidatesChangedDelegate` срабатывает, только когда поменялись порядок или выбор.
- Интерфейс `IPlayerInteractive` (`GetInteractionType`, `Interact`, `GetInteractionName`, `GetInteractionDetail`), BlueprintNativeEvent — можно
  реализовывать и в BP. `EInteractionType`: `None`, `Open` (контейнер), `Trade` (предложение магазина), `Press` (кнопка
  головоломки), `Insert` (механизм, подпись POWER), `Enter` (выход); значения только дописываются в конец (их хранят
  блюпринты). Имя — `UInteractionComponent::GetCandidateName`:
  `GetInteractionName`, а если пусто — имя актора; у `AItemsContainer` это `DisplayName` (у `BP_ItemsContainer` — «Container»).
  Строка списка — `GetCandidateLabel` = `GetActionLabel(тип)` + « · » + имя; слова и вид строки — Project Settings → Game → Interaction.
- `ATypicalShooterPlayerController::PrimaryInteract` (на `IA_Interact`):
  1. если контейнер уже открыт — закрывает инвентарь и контейнер;
  2. иначе берёт **выбранного** кандидата (`FindInteractionTarget` → `GetSelectedCandidate`) и вызывает `Interact`;
  3. если это `AItemsContainer` — открывает экран инвентаря и контейнер ([InventoryUI.md](InventoryUI.md)).
- `PlayerTick` закрывает контейнер (но не инвентарь), если игрок вышел из радиуса или контейнер уничтожен.
- `IA_InteractionSelect` (колесо, D-pad вверх / вниз) цель больше не выбирает: `HandleInteractionSelect` работает только у
  наблюдателя, см. [GameLoop](GameLoop.md).
- Раскладка списка-барабана — чистая функция [`InteractionListLayout::Build`](../../Source/TypicalShooter/Public/Interaction/InteractionListLayout.h)
  (R6 / R6a): на каждый из `VisibleSlots` слотов — индекс элемента (`INDEX_NONE` = пусто), прозрачность и признак выбора;
  выбранный элемент всегда в `SelectedSlot`, соседи вокруг, за концами списка слоты пусты, элементы в крайних слотах —
  `EdgeSlotOpacity` (выбранный не тускнеет).
- HUD: [`UInteractionListWidget`](../../Source/TypicalShooter/Public/UI/Widget/InteractionListWidget.h) (родитель
  `BP_InteractionHint` в `BP_HUD`) в `NativeConstruct` создаёт `VisibleSlots` строк `RowClass` в панель `Rows`
  (BindWidget) и раскладывает в них кандидатов пешки владельца по `InteractionListLayout::Build` — по событиям, без опроса
  каждый кадр: следит за пешкой игрока (`OnPossessedPawnChanged`), сигналом её компонента «кандидаты / выбор изменились»
  (`GetCandidatesChangedDelegate`) и открытием / закрытием экранов (`GetScreenOpenChangedDelegate`). Сдвиг строк —
  функция времени с момента смены выбора (`GetScrollOffset`), `NativeTick` только двигает строки на экране, поэтому
  список работает и проверяется одинаково с отрисовкой и без (`-NullRHI`). Пока есть
  цели, `NativePaint` рисует поверх пиксельную рамку HUD (`bDrawFrame`, `MakeFrameBrush`: только края, цвет Frame) вокруг
  строк в покое — от левого верхнего угла виджета, ширина самой широкой строки × все слоты + `FramePadding`; раскладка и
  скольжение строк от неё не зависят (HudStyle U3).
  Строка — [`UInteractionListRowWidget`](../../Source/TypicalShooter/Public/UI/Widget/InteractionListRowWidget.h)
  (родитель `BP_InteractionItem`: `NameText`, `KeyHint` = `BP_KeyHint`, виден только у выбранной). Пустая строка —
  `Hidden` (место сохраняется, выбранная не прыгает). Текст подсказки (`KeyText` внутри `BP_KeyHint`) — `InteractionKeyHint::Label`:
  «X» после геймпада, иначе «E» (последнее устройство — `UInputDeviceSubsystem::GetMostRecentlyUsedHardwareDevice`). Пустой список или открытый инвентарь — все строки пустые (сам
  виджет не скрывается, иначе перестанет тикать).
  Сдвиг (R6): когда выбранный актор меняется, панель `Rows` смещается на разницу его нового и старого индекса (в
  строках, `GetScrollOffset`) и линейно возвращается к 0 со скоростью строка за `ScrollAnimTime` (0 = мгновенно);
  смещение — `SetRenderTranslation` на высоту строки.
- Контур (R8): каждый кадр `ATypicalShooterPlayerController::UpdateInteractionHighlight` (в `PlayerTick`) при смене
  выбранного актора снимает подсветку с прежнего и ставит на новый (не в виджете списка: свёрнутый виджет не тикает и
  оставлял контур, когда игрок уходил от цели) —
  [`InteractionHighlight::Apply`](../../Source/TypicalShooter/Public/Interaction/InteractionHighlight.h) включает
  custom depth со stencil `StencilValue` (1) на видимых примитивах актора (коллизионные `UShapeComponent` не трогает).
  Пустой список / открытый инвентарь = нет выбранного = нет контура. Подсветка только у локального игрока (это UI).
  Рисует контур post-process материал `M_PP_InteractionOutline` (блендабл камеры `BP_FirstPersonCharacter`).

## Настройка контента
Чтобы объект стал интерактивным: коллизия с объектным каналом «PlayerInteraction» (Overlap) +
реализация `IPlayerInteractive`. Имя в списке — `GetInteractionName` (у контейнера — свойство `DisplayName`,
категория Interaction).

Список в HUD: `Content/UI/Widgets/Common/Common/Common/BP_InteractionHint` (корень — вертикальный бокс `Rows`; настройки `RowClass`,
`VisibleSlots`, `SelectedSlot`, `EdgeSlotOpacity`, `ScrollAnimTime`), вид строки — `BP_InteractionItem`, подсказка —
`BP_KeyHint` (текст `KeyText`). **Грабли:** экземпляр `BP_InteractionHint` внутри `BP_HUD` хранит свои значения
свойств — правка дефолтов класса на него не переносится, `RowClass` выставлен на самом экземпляре (без него строки не
создаются, в лог идёт предупреждение `no rows created`).

Контур: `Content/UI/Materials/Common/Common/Common/M_PP_InteractionOutline` (Post Process, после тонмаппинга; параметры `Thickness` —
толщина в текселях, по умолчанию 2, `OutlineColor` — золотой, «интерактивное» по [арт-направлению](../ArtDirection.md)):
соседние сэмплы `CustomStencil` минус центр. Тот же материал почти белым обводит оглушённых врагов по метке `StunnedStencil`
([PushAndStun](PushAndStun.md) R20). Подключён в `PostProcessSettings.WeightedBlendables` камеры
`First Person Camera` у `BP_FirstPersonCharacter`. Требует в Project Settings → Rendering «Custom Depth-Stencil Pass»
= Enabled with Stencil (`r.CustomDepth=3` в `DefaultEngine.ini`).

## Тесты
- `TypicalShooter.Inventory.UIFlow` — E и геймпадная X у контейнера открывают его.
- `TypicalShooter.Interaction.Sort.*` (`InteractionSortTest.cpp`, без мира) — оценка, порядок при разных весах,
  стабильность при равных оценках.
- `TypicalShooter.Interaction.Selection.*` (`InteractionSelectionTest.cpp`) — следование за первым, шаг с упором,
  закрепление и его сброс.
- `TypicalShooter.Interaction.Component.*` (`InteractionComponentTest.cpp`, голый мир, настоящие async overlap) —
  только интерактивные акторы в радиусе, порядок и пересортировка при повороте, шаг, закрепление при повороте,
  сброс при уничтожении, делегат без лишних срабатываний.
- `TypicalShooter.Interaction.ActionLabel` (`InteractionActionTest.cpp`, голый мир) — тип действия контейнера, предложения
  магазина, механизма, кнопки и выхода, подпись строки «действие · имя», без действия / без актора.
- `TypicalShooter.Interaction.Name` (`InteractionNameTest.cpp`) — имя контейнера по умолчанию, настроенное, откат на имя
  актора.
- `TypicalShooter.Interaction.Flow` (`InteractionFlowTest.cpp`, PIE) — два контейнера рядом: D-pad и колесо не меняют
  выбор, при открытом инвентаре выбор не двигается, E открывает выбранный контейнер.
- `TypicalShooter.Interaction.ListLayout.*` (`InteractionListLayoutTest.cpp`) — сдвиг вокруг фиксированного слота,
  концы списка и короткий список, прозрачность краёв, параметры.
- `TypicalShooter.Interaction.ListWidget` (`InteractionListWidgetTest.cpp`, PIE, общее состояние в
  `InteractionListTestState.h`) — пусто без целей; выбранная в среднем ряду с подсказкой, соседняя ниже; сдвиг строк
  после шага выбора, контур только у выбранного; всё скрыто и контура нет при открытом инвентаре.
- `TypicalShooter.Interaction.KeyHint` (`InteractionKeyHintTest.cpp`) — подпись клавиши по устройству.
- `TypicalShooter.Interaction.Highlight` (`InteractionHighlightTest.cpp`, голый мир) — custom depth + stencil на меше,
  коллизия не тронута, выключение.
- `TypicalShooter.Interaction.ListScroll` (`InteractionListScrollTest.cpp`, PIE) — после шага вниз строки ещё едут
  (смещение между 0 и 1), к концу `ScrollAnimTime` на месте; шаг вверх — смещение в другую сторону; при 0 — мгновенно.

## Ограничения и грабли
- Взаимодействие клиентское (UI); для действий, меняющих состояние мира, нужен будет server RPC.
- Подсказка клавиши E / X определяется по последнему устройству через `UInputDeviceSubsystem`; синтетический ввод
  тестов (`InputKey`) его не меняет: подпись проверена чистой функцией, «E» — вручную в PIE, «X» с живым геймпадом не
  проверялась.
- `IPlayerInteractive` акторы без видимых примитивов (только коллизия) контура не получат.

## Открытые задачи
- [ ] Другие типы взаимодействия (подбор предмета с земли и т.п.).
- [ ] Мультиплеерная проверка выбора цели (клиент → `ServerTransferItem` с выбранным контейнером).

---
_Сверено с кодом: 2026-12-31_
