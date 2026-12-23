# Стиль HUD и инвентаря

**Статус:** ✅ готово, влито в `main`: стиль в одном месте, пиксельный шрифт, палитра, рамки, прицел,
печати ячеек, дорожки энергосети, пиксельные иконки; покрыто тестами `TypicalShooter.HudStyle.*` и скриншот-тестом.

> **Генераторы удалены (2026-12-21, [RemoveGenerators.md](RemoveGenerators.md)).** Коммандлеты `-run=Apply*Content` /
> `ImportHudAssets` и их `.cpp`, упомянутые ниже, больше не существуют: ассеты, которые они создали, правятся руками в
> редакторе. Упоминания — история того, как ассеты появились.

## Что это
Приводим весь интерфейс (боевой HUD, список целей, экран инвентаря, иконки предметов) к
[арт-направлению](../ArtDirection.md): пиксельный шрифт, ограниченная контрастная палитра, пиксельные рамки и иконки,
гекс-сетка инвентаря как оккультная схема / печатная плата. UI рисуется в полном разрешении, поверх сцены.

## Требования
- R1. Стиль задаётся в одном месте: `UHudStyleSettings` (Project Settings → Game → HUD Style) — палитра (именованные
  цвета) и шрифты (размеры кратны базовому пикселю шрифта). Все C++-виджеты HUD и инвентаря берут цвета и шрифты оттуда;
  захардкоженных `FCoreStyle::GetDefaultFontStyle` / `FLinearColor(...)` в UI-коде не остаётся.
- R2. Палитра по арт-направлению: тёмные приглушённые панели, светлый текст; **циан** — игрок (здоровье, патроны,
  курсор, прицел); **золото** — интерактивное (выбор, цели взаимодействия, подсказка клавиши); **красный** — опасность
  (мало здоровья, нет патронов, перезарядка / кулдаун); цвета редкости лута приведены к палитре.
- R3. Пиксельный шрифт — свободный (SIL OFL), с кириллицей; импортирован в проект вместе с текстом лицензии и
  рендерится без размытия.
- R4. Боевой HUD в новом стиле: здоровье (число + полоса; цвет опасности при низком здоровье), боеприпасы / граната /
  щит, **пиксельный прицел** по центру экрана, список целей взаимодействия и подсказка клавиши. Панели — в пиксельной
  рамке (9-slice текстура, фильтрация Nearest).
- R5. Экран инвентаря: ячейки сетки — «печати» (пиксельная гекс-текстура), связи энергосети — дорожки печатной платы
  (ломаные под углами сетки, контактные площадки на концах), подсветки (наведение / выбор / курсор / цель переноса) —
  цветами палитры; панель информации о предмете — шрифтом и цветами стиля.
- R6. Пиксельные иконки 32×32 (Nearest, без мипмапов, группа UI) для всех тестовых предметов уровня и шаблонов лута;
  заглушки `T_UE_Logo_M` у предметов не остаётся.
- R7. Поведение UI не меняется: все существующие тесты (`Inventory.UIFlow`, `Interaction.*`, `Shooting.Flow`, …)
  зелёные без правок ожиданий.

**Вне рамок:** пикселизация и квантование самой сцены (пост-процесс), главное меню / пауза, переназначение клавиш и
иконки кнопок геймпада, анимированные VFX интерфейса (кроме простого мигания), локализация.

**Открытые вопросы:**
- ~~Какой шрифт~~ — с 2026-12-17 **VT323** (выбран по скриншотам экрана инвентаря с пятью шрифтами; кириллицы в нём
  нет — когда она понадобится, берём **Tiny5**). Раньше — Handjet (узкий матричный, кириллица; выбран по превью
  [Hellcorp HUD Fonts](https://claude.ai/artifact/Hs7Le7RAbkLZrqEpKgXCq4)).
- ~~Как импортировать без ручной работы в редакторе~~ — свой коммандлет `ImportHudAssets` (исходники в `SourceArt/`).

## План итераций
- [x] 1. `UHudStyleSettings` + доступ `HudStyle::Get()`: палитра по умолчанию (R2) и шрифты-заглушки — тест: `TypicalShooter.HudStyle.Defaults`
- [x] 2. Пиксельный шрифт: скачать выбранный OFL-шрифт, импортировать (`UFont`, лицензия рядом), прописать в настройках — тест: `TypicalShooter.HudStyle.Font`
- [x] 3. Счётчики здоровья / боеприпасов: шрифт и цвета из стиля, цвет здоровья по доле (`HudColors::ForHealth`) — тест: `TypicalShooter.HudStyle.Counters`
- [x] 4. Полоса здоровья в `UHealthCounterWidget` — тест: `TypicalShooter.HudStyle.HealthBar`
- [x] 5. Пиксельный прицел `UCrosshairWidget` (цвет игрока) в `BP_HUD` — тест: `TypicalShooter.HudStyle.Crosshair`
- [x] 6. Список целей и подсказка клавиши в стиле (строки, выделенная строка золотом) — тест: `TypicalShooter.HudStyle.InteractionList`
- [x] 7. Пиксельная рамка панелей (генерируемая 9-slice текстура), применена к панелям HUD и инвентаря — тест: `TypicalShooter.HudStyle.Frame` + скриншот `PowerGrid.Flow`
- [x] 8. Сетка инвентаря: цвета подсветок из стиля, текстура ячейки-«печати» — тест: `TypicalShooter.HudStyle.GridColors`
- [x] 9. Связи энергосети как дорожки платы: геометрия ломаной между гексами (`PowerGridTrace`) + отрисовка — тест: `TypicalShooter.HudStyle.PowerTrace`
- [x] 10. Панель информации о предмете и цвета редкости в стиле — тест: `TypicalShooter.HudStyle.ItemInfo`
- [x] 11. Пиксельные иконки предметов (генерация 32×32, импорт, назначение тестовым предметам и шаблонам лута) — тест: `TypicalShooter.HudStyle.ItemIcons`
- [x] 12. Скриншот-тест HUD + инвентаря для визуальной сверки, документация — тест: `TypicalShooter.HudStyle.Flow`
- [x] 13. Граната и щит — полосы под запасом патронов: полная = готово, красная заливается на кулдауне, у поднятого щита — остаток ёмкости — тест: `TypicalShooter.HudStyle.SlotBars`

Боевой HUD на MVP, как инвентарь (модель — интерфейс на игровом компоненте, презентер — UObject, вид — Slate-виджет;
вместо опроса пешки каждый кадр — события модели):
- [x] 14. Здоровье: `IHealth_Model` на `UHealthComponent`, `UHealth_Presenter`, вид `SHealthCounter`, база `UPawnHudWidget` (следует за пешкой игрока) — тест: `TypicalShooter.CombatHud.Health`
- [x] 15. Запас патронов: модель `UAmmoReserveComponent` (новый компонент персонажа), `UAmmoReserve_Presenter`, вид `SAmmoReserveCounter` — тест: `TypicalShooter.CombatHud.AmmoReserve`
- [x] 16. Граната / щит: модель `UReceiverSlotsStatusComponent` (события кулдаунов, щита, энергосети и конца кулдауна), `UReceiverSlots_Presenter`, вид `SReceiverSlotBars` сам дорисовывает кулдаун по времени — тест: `TypicalShooter.CombatHud.ReceiverSlots`
- [x] 17. Пустой магазин («0/12») и его полоса — цветом опасности (R2) — тест: `TypicalShooter.HudStyle.EmptyMagazine`

## Доработки после прогона 2026-12-09 (ветка `feature/todo-medium-fixes`)
- R-U1. **Читаемость**: роли `Tiny` / `Small` крупнее; мелкий текст (инфо-панель, подписи энергосети, цены) —
  с тёмной обводкой для контраста с фоном.
- R-U2. **Дорожки энергосети** не лежат на спицах граней соседних предметов (смещены от линии центр–центр).
- R-U3. **Рамка списка целей** (`BP_InteractionHint`) — без сдвига раскладки барабана.

- [x] U1. Шрифты и контраст — тест: `TypicalShooter.HudStyle.Readability`
- [x] U2. Смещение дорожек — тест: `TypicalShooter.HudStyle.PowerTrace` (дополнить)
- [x] U3. Рамка списка целей — тесты: `Interaction.ListWidget`, `HudStyle.InteractionList`

## Как устроено
- Стиль: [`UHudStyleSettings`](../../Source/TypicalShooter/Public/UI/Style/HudStyleSettings.h) (Config=Game,
  Project Settings → Game → HUD Style) — палитра `EHudColor` (Panel, Frame, Text, TextDim, Player, Interactive, Danger,
  Hell; по умолчанию — значения из превью, sRGB hex) и роли шрифтов `EHudFont` (Tiny / Small / Body / Heading / Counter:
  размер + начертание) поверх `FontFamily` (`UFont`). Размеры кратны `FontGridSize` (9.375 — один экранный
  пиксель на пиксель шрифта при 1080p), иначе штрихи разной толщины: Tiny / Small / Body 18.75, Heading 28.125,
  Counter 37.5; подписи в клетках сетки — с шагом в половину (`FInventoryCellMetrics::GetLabelFont`); `HudStyle::Font` даёт Tiny / Small тёмную обводку 1 px
  (чёрный, 0.85), чтобы мелкий текст читался поверх дорожек энергосети и сцены. Размеры заданы и в
  `Config/DefaultGame.ini`; тексты блюпринтов виджетов после их смены перестилизуются руками.
- Доступ из кода: [`HudStyle::Color` / `HudStyle::Font`](../../Source/TypicalShooter/Public/UI/Style/HudStyle.h);
  без `FontFamily` — шрифт движка того же размера.
- Шрифт: VT323 (SIL OFL 1.1, Google Fonts, одно начертание, без кириллицы) — исходник и лицензия в
  `SourceArt/Fonts/VT323/`. Для кириллицы шрифт уже выбран — **Tiny5** (SIL OFL, Google Fonts), вопрос заново не открывать:
  em 8 px, поэтому чёткие размеры кратны 6 pt; строки выше, чем у VT323 (на 18 pt панель характеристик не вмещалась).
  Ассеты VT323: `Content/UI/Fonts/FF_VT323_Regular` (`UFontFace`, хинтинг **Monochrome** —
  растеризация без сглаживания, данные внутри ассета) и `F_VT323` (`UFont`, Runtime, начертания Regular / Bold
  на одном файле). Прежние ассеты Handjet удалены (`Docs/ContentCleanup.md`).
- Цвета по состоянию: [`HudColors`](../../Source/TypicalShooter/Public/UI/Style/HudColors.h) — `ForHealth` (цвет игрока,
  при доле ≤ `LowHealthFraction` (0.3) — опасность, без максимума — TextDim).
- Счётчики `UHealthCounterWidget` / `UAmmoCounterWidget`: вместо своих `Font` / `ColorAndOpacity` — `FontRole`
  (по умолчанию Counter) из стиля; здоровье красится `HudColors::ForHealth`, запас патронов — цветом игрока.
- Боевой HUD — MVP (папка `UI/CombatHud/`): UMG-обёртки наследуют
  [`UPawnHudWidget`](../../Source/TypicalShooter/Public/UI/Widget/PawnHudWidget.h) — следит за пешкой игрока
  (`OnPossessedPawnChanged`) и ищет на ней компонент с интерфейсом модели (`FindModel`); презентер подписывается на
  событие модели и толкает данные в вид, вид только рисует последнее присланное.
  - Здоровье: модель `IHealth_Model` (`GetHudHealth`, событие при смене Health / MaxHealth) — `UHealthComponent`;
    `UHealth_Presenter`; вид [`SHealthCounter`](../../Source/TypicalShooter/Public/UI/Slate/HealthCounter.h)
    (`HealthDisplay::FormatHealth`, полоса, цвет).
  - Запас патронов: модель `IAmmoReserve_Model` (`GetHudAmmoReserves` — непустые запасы по видам, событие при смене
    любого атрибута запаса) — [`UAmmoReserveComponent`](../../Source/TypicalShooter/Public/Shooting/AmmoReserveComponent.h)
    (создаётся в конструкторе `ATypicalShooterCharacter`); `UAmmoReserve_Presenter`; вид
    [`SAmmoReserveCounter`](../../Source/TypicalShooter/Public/UI/Slate/AmmoReserveCounter.h)
    (`AmmoDisplay::FormatReserves`).
  - Граната / щит: модель `IReceiverSlots_Model` (`GetHudReceiverSlot` = `ReceiverStatusDisplay::GetStatus`: состояние,
    заливка, скорость заливки `FillRate` = 1 / длительность кулдауна) —
    [`UReceiverSlotsStatusComponent`](../../Source/TypicalShooter/Public/PowerGrid/ReceiverSlotsStatusComponent.h)
    (компонент персонажа): событие при смене энергосети, старте кулдауна (`UReceiverCooldownsComponent::GetChangedDelegate`,
    на клиенте — `OnRep_Cooldowns`), смене щита (`UShieldComponent::GetStateChangedDelegate`, `OnRep_State`) и по
    таймеру в конце ближайшего кулдауна. `UReceiverSlots_Presenter` толкает оба слота; вид
    [`SReceiverSlotBars`](../../Source/TypicalShooter/Public/UI/Slate/ReceiverSlotBars.h) между толчками сам растит
    заливку кулдауна на `FillRate` × прошедшее время (презентеру не нужно толкать каждый кадр).
  - `UAmmoCounterWidget` — рамка, внутри `SAmmoReserveCounter` и под ним `SReceiverSlotBars`, по презентеру на каждый.
    _Запас удалён фичей [источники питания](PowerSources.md): теперь внутри `SPowerSourceList` (строки источников) и
    `SReceiverSlotBars` со строкой магазина (AMMO / GRENADE / SHIELD)._
- Под текстом здоровья — пиксельная полоса (`SProgressBar` с плоскими кистями: дорожка Panel, заливка цветом
  `ForHealth`, рамка Frame `BarFrame` px); размер `BarSize`, доля — `HealthDisplay::GetFraction` (0..1).
  Сама полоса — общий [`HudBar::Make`](../../Source/TypicalShooter/Public/UI/Style/HudBar.h) (кисти в `FHudBarStyle`).
- Граната / щит: строка на слот — подпись (`SlotFontRole`, TextDim) и полоса `SlotBarSize`; заливка: готово = 1,
  кулдаун = прошедшая доля, поднятый щит = ёмкость / максимум; цвет — `HudColors::ForReceiverSlot` (готово — игрок,
  кулдаун — опасность, щит поднят — текст; пустой магазин — опасность и в готовом состоянии,
  `ForReceiverSlot(FReceiverSlotStatus)`). Без рабочего приёмника в слоте строка свёрнута.
- Прицел: [`SPixelCrosshair`](../../Source/TypicalShooter/Public/UI/Slate/PixelCrosshair.h) рисует 4 штриха (+ точку в
  центре) плоскими прямоугольниками в целых пикселях (`PixelCrosshair::Rects`, форма `FPixelCrosshairShape`: Gap /
  Length / Thickness / bCenterDot); UMG-обёртка `UCrosshairWidget` (цвет игрока) стоит в `BP_HUD.Crosshair` —
  первый ребёнок корневого канваса (под экраном инвентаря), якорь и выравнивание по центру, Auto Size. Прямоугольники
  привязываются к целым физическим пикселям (`PixelCrosshair::SnapToPixels`, не меньше пикселя).
  Вокруг центра прицел рисует хитмаркеры (`PixelHitMarker`, `ShowHitMarker`): `UCrosshairWidget` — `UPawnHudWidget`,
  следит за `UHitMarkerComponent` пешки (см. `EnemyTactics.md`, R26).
- Тексты в UMG-блюпринтах (`BP_InteractionItem`, `BP_KeyHint`; экран инвентаря собран в C++ и берёт стиль сам)
  красит шаг коммандлета [`HudWidgetRestyle`](../../Source/TypicalShooter/Private/UI/Style/HudWidgetRestyle.h)
  (`HudTextStyle::Apply` = роль шрифта + цвет палитры): явные правила (заголовки панелей и `KeyText` — Heading, клавиша —
  золотом), текст внутри кнопки — Body / Interactive, остальное — Body / Text. После смены стиля — перезапустить
  коммандлет.
- Рамка: `SourceArt/UI/T_UI_Frame.png` (12×12, рисует `SourceArt/UI/Generate-HudTextures.ps1`) — **в оттенках
  серого**: белый бордюр 2 px со срезанными углами, тёмная линия, серая полупрозрачная заливка. Цвет даёт тинт кисти:
  [`HudStyle::FrameBrush(EHudColor)`](../../Source/TypicalShooter/Public/UI/Style/HudStyle.h) — 9-slice (`FrameSlice` 4 из
  `FrameSize` 12, масштаб `FrameScale` 2), с тинтом Frame заливка выходит близкой к Panel. Импорт — `T_UI_Frame`
  (Nearest, без мипов, группа UI, UserInterface2D), путь — `UHudStyleSettings::FrameTexture`.
- Где рамка: счётчики здоровья / боеприпасов (свой `SBorder`, `FramePadding`); превью персонажа и кнопка
  Take all на экране инвентаря (`HudStyle::ButtonStyle`: рамка Frame, при наведении / нажатии — Interactive); клавиша в `BP_KeyHint` — всегда Interactive.
- Сетка инвентаря: под каждой ячейкой — «печать» `T_UI_CellSeal` (28×32 pointy-top гекс: контур, 6 «заклёпок» в
  углах, полый ромб в центре; тоже из `Generate-HudTextures.ps1`), путь — `UHudStyleSettings::CellTexture`, кисть —
  `HudStyle::CellBrush()`. Цвета ячеек и подсветок — `HudColors::ForGrid()` (ячейка Frame, наведение — бледный Text,
  выбор — Interactive 0.4, цель переноса — Interactive 0.7, курсор — Player 0.5) — значения по умолчанию аргументов
  `SInventoryGrid`. У `UInventoryGridWidget` больше нет своих `CellBrush` / `*CellColor`. Подписи предметов в ячейках —
  роль шрифта **Tiny**, цвет Text.
- Энергосеть на сетке — «печатная плата»: связь = дорожка
  [`PowerGridTrace::Route`](../../Source/TypicalShooter/Public/UI/PowerGrid/PowerGridTrace.h) (от 30 % до 70 % пути между
  центрами, участок под 45° + участок по оси, целые пиксели, без сглаживания, 2 px) с контактными площадками 4×4 на
  концах (`InventoryGridPowerPaint.cpp`). Рисуется `PowerGridTrace::RouteBeside` (U2): тот же маршрут, сдвинутый вбок
  от линии центр–центр на `SideFraction` (0.2 расстояния, вправо по ходу связи) — на этой линии лежат спицы общей грани. Спицы открытых граней предмета — тонкие (0.1 гекса, без сглаживания). Цвета —
  `PowerGridOverlay::PoweredColor()` (Player), `UnpoweredColor()` (TextDim), `SlotColor()` (метки слотов, Interactive);
  подписи мощности и слотов — шрифт Tiny.
- Панель информации (`SInventoryItemInfo`): имя — Heading (цвет редкости, без неё — Text), редкость — Small, описание —
  Body (U1), тип / мощность энергосети — Small / Text, ступени эффекта и текст проклятия — Small, `HudColors::ForPowerStep` (достигнутая —
  Player, как запитанные связи; иначе TextDim), проклятие — `HudColors::ForCurse` (Danger: фиолетового в палитре нет,
  а проклятие — угроза).
- Редкость: шкала палитры `Common B8BFCC`, `Rare 4F8CFF`, `Epic B45CFF` (в превью ещё `Uncommon 6FD36B`,
  `Legendary FF8A1F` — ассетов пока нет); цвета `DA_Rarity_*` выставляет шаг коммандлета `ApplyRarityPalette` (сохраняет
  только изменившиеся).
- Иконки предметов: 13 пиксельных 32×32 (`SourceArt/UI/Icons/Generate-ItemIcons.ps1`: примитивы в палитре + авто-обводка
  #0B0D12) → `/Game/Items/Icons/Common/Common/Common/T_Icon_*` (Nearest, без мипов). Иконка выставляется в самом предмете руками (`FInfo_ItemFragment::Icon`
  у ассетов `DA_Item_*`, `BP_FirstPersonCharacter.StartingItems`, контейнеров уровня; `DefaultIcon` шаблонов лута);
  подбор по имени (`ItemIcons::ForName`) удалён вместе с генераторами (2026-12-21). У предметов энергосети иконка в ячейке меньше (отступ 16 вместо 4), чтобы
  спицы граней оставались видны.
- Строка списка целей (`UInteractionListRowWidget::ShowEntry`) красит имя `HudColors::ForInteractionRow`: выбранная —
  золотом (Interactive), остальные — Text.

## Настройка контента
- Шрифт, текстуры HUD, иконки и тексты UMG-блюпринтов — обычные ассеты, правятся в редакторе (их когда-то импортировал
  удалённый `ImportHudAssets`); `SourceArt/` хранит исходники (TTF + OFL, PNG). `FontFamily` — в `DefaultGame.ini`.
- Цвета, размеры шрифтов, отступы (`Spaces`: шкала `EHudSpace`, код берёт `HudStyle::Space`), экран привязок клавиш и голограмма
  выхода — Project Settings → Game → HUD Style.
- Тексты строк оружия / гранаты / щита и источников, их ширина, вид и время метки попадания — Project Settings → Game → Combat HUD
  (`UCombatHudSettings`).
- Форма прицела, размер полос здоровья и источников — на виджетах внутри `BP_HUD`; список взаимодействий — в `BP_InteractionHint`.
  У виджета, созданного из кода без блюпринта, эти размеры нулевые.

## Тесты
- `TypicalShooter.HudStyle.Defaults` (`HudStyleTest.cpp`) — палитра по арт-направлению, размеры ролей растут,
  `HudStyle::Font` даёт рабочий шрифт.
- `TypicalShooter.HudStyle.Font` (`HudStyleFontTest.cpp`) — `FontFamily` = загружаемый `UFont` с начертаниями
  Regular / Bold (Monochrome, Inline, с данными), `HudStyle::Font` отдаёт его с начертанием роли.
- `TypicalShooter.HudStyle.Counters` (`HudStyleCountersTest.cpp`) — пороги `HudColors::ForHealth`; оба счётчика строят
  текст шрифтом роли Counter из стиля.
- `TypicalShooter.HudStyle.HealthBar` (`HudStyleHealthBarTest.cpp`) — `GetFraction` (обрезка, нет максимума), в
  счётчике есть полоса и текст, без пешки полоса пуста. Поиск по дереву Slate — `Tests/SlateTreeTestUtils.h`.
- `TypicalShooter.HudStyle.Crosshair` (`HudStyleCrosshairTest.cpp`) — размер и прямоугольники штрихов / точки, цвет
  игрока, желаемый размер виджета. `HudStyle.CrosshairSnapsToPixels` — привязка к целым физическим пикселям, не меньше
  пикселя (в маленьком окне, DPI-масштаб 0.49, штрих в 2 единицы был 0.98 px и пропадал — так было у клиента PIE).
- `TypicalShooter.HudStyle.InteractionList` (`HudStyleInteractionListTest.cpp`) — рамка списка (U3: кисть Border цвета
  Frame, `BP_InteractionHint.bDrawFrame`), цвета строк, `HudTextStyle::Apply`, и
  что в ассетах `NameText` / `KeyText` уже в шрифте и цвете стиля (падает, если коммандлет не запускали после смены
  стиля).
- `TypicalShooter.HudStyle.Frame` (`HudStyleFrameTest.cpp`) — текстура рамки (Nearest, без мипов, UI), `FrameBrush`
  (9-slice, тинт), корни панелей инвентаря — `UBorder` с рамкой, кнопки — рамка и золото при наведении, счётчики в рамке.
- `TypicalShooter.HudStyle.GridColors` (`HudStyleGridColorsTest.cpp`) — `HudColors::ForGrid` (оттенки палитры, цель
  переноса ярче выбора), значения по умолчанию `SInventoryGrid`, текстура печати (Nearest) и её кисть в
  `UInventoryGridWidget`, шрифт подписи `SInventoryGridItem`.
- `TypicalShooter.HudStyle.PowerTrace` (`HudStylePowerTraceTest.cpp`) — маршрут дорожки (прямая / 45° + ось, привязка к
  пикселям, обратное направление) и цвета энергосети из палитры; `RouteBeside` (U2) — каждая точка в стороне от линии
  центров (0.1–0.3 расстояния), целые пиксели, середина — у общей грани.
- `TypicalShooter.HudStyle.ItemInfo` (`HudStyleItemInfoTest.cpp`) — цвета ступеней / проклятия, шрифты имени,
  редкости и описания (Body) в `SInventoryItemInfo`, цвет имени без редкости, цвета `DA_Rarity_*`.
- `TypicalShooter.HudStyle.Readability` (`HudStyleReadabilityTest.cpp`, U1) — Tiny ≥ 14, Small ≥ 16, Body крупнее
  Small; у Tiny / Small тёмная обводка ≥ 1 px; контраст Text / Panel ≥ 10, TextDim / Panel ≥ 4.5; описание в панели
  предмета — Body.
- `TypicalShooter.HudStyle.ItemIcons` (`HudStyleItemIconsTest.cpp`) — каждая иконка в `/Game/Items/Icons` чёткая
  (Nearest, без мипов), ни у одного предмета `BP_FirstPersonCharacter.StartingItems`, ассетов `DA_Item_*`, шаблонов лута и
  контейнеров тестовой карты нет
  заглушки `T_UE_Logo_M`.
- `TypicalShooter.CombatHud.Health` (`CombatHudHealthTest.cpp`) — презентер с фейковым видом: пусто без модели,
  здоровье при назначении модели, обновление при смене Health / MaxHealth, отписка от старой модели; текст, полоса и
  цвет `SHealthCounter`. `CombatHud.HealthArrivesBeforeBeginPlay` — клиент: HUD следит за пешкой и здоровье пришло по
  сети раньше `BeginPlay` компонента (без событий изменения) — `UHealthComponent` сообщает HUD в конце `BeginPlay`
  (раньше панель здоровья у клиента оставалась пустой; в PIE это проверяет `Enemies.WeakSpots.Flow`).
- `TypicalShooter.CombatHud.ReceiverSlotsChangedBeforeBeginPlay` — клиент: перезарядка пришла по сети раньше `BeginPlay`
  `UReceiverSlotsStatusComponent` — он сообщает HUD состояние в конце `BeginPlay` и ждёт конца идущей перезарядки.
  `CombatHud.CooldownRemainingWithinDuration` — остаток перезарядки не больше её длины (оценка серверного времени у
  клиента сначала отстаёт: стартовая перезарядка длиной 0 выглядела как идущая). Раньше у клиента строка оружия
  застревала на RELOAD с пустой полосой.
- `TypicalShooter.CombatHud.AmmoReserve` (`CombatHudAmmoReserveTest.cpp`) — презентер с фейковым видом: пусто без модели
  и при пустом запасе, обновление при смене атрибутов запаса (строка на непустой вид), отписка; текст
  `SAmmoReserveCounter`.
- `TypicalShooter.CombatHud.ReceiverSlots` (`CombatHudReceiverSlotsTest.cpp`) — модель + презентер с фейковым видом:
  слоты скрыты без модели, событие энергосети (граната готова), старт кулдауна (пусто, `FillRate` = 1/4), конец кулдауна
  по таймеру, щит поднят и принял урон, отписка; `SReceiverSlotBars` сам растит заливку, обрезает на 1, цвет кулдауна,
  скрытая строка свёрнута.
- `TypicalShooter.HudStyle.SlotBars` (`HudStyleSlotBarsTest.cpp`) — состояние и заливка слотов гранаты / щита (нет
  приёмника, готово, кулдаун и его заполнение, поднятый щит), их цвета, две полосы в счётчике патронов.
- `TypicalShooter.HudStyle.EmptyMagazine` (`HudStyleEmptyMagazineTest.cpp`) — строка оружия: заряженный магазин в цвете
  игрока, «0/12» — в цвете опасности; слот без магазина (граната) — игрок.
- `TypicalShooter.HudStyle.Flow` (`HudStyleFlowTest.cpp`, PIE) — у контейнера с тестовыми предметами: прицел построен и
  видим, список целей показывает контейнер с подсказкой клавиши; E открывает контейнер, у всех его предметов
  пиксельные иконки. Сохраняет `Saved/Screenshots/WindowsEditor/HudStyleFlow_Combat.png` и `HudStyleFlow_Inventory.png`.
- Визуальная сверка: `HudStyle.Flow` и `TypicalShooter.PowerGrid.Flow` в рендерящем редакторе (без `-NullRHI`) сохраняют
  скриншоты HUD и инвентаря (`PowerGridFlow.png` — сетка энергосети и панель информации).

## Ограничения и грабли
- Новый виджет, добавленный в дерево UMG-блюпринта из кода, должен получить GUID
  (`UWidgetBlueprint::OnVariableAdded`), иначе компилятор блюпринта падает в ensure.
- Кисть с текстурой в UObject-виджете держать в `UPROPERTY(Transient)` — иначе текстуру может собрать GC.
- Импорт текстуры пропускается, если пиксели исходника совпадают с ассетом (`HudTextureImport`): иначе каждый запуск
  коммандлета менял бы GUID источника и ассеты, ссылающиеся на текстуру. Перекрашенные блюпринты пересохраняются при
  каждом запуске — проверяйте `git status` (если правила не менялись, их пересохранение можно откатить).
- В коммандлете уровень грузится без внешних акторов (One File Per Actor) — их пакеты из
  `Content/__ExternalActors__/<путь уровня>` догружаются явно.
- Новому предмету с `FInfo_ItemFragment` иконку ставят руками; `HudStyle.ItemIcons` падает, если её нет.

## Открытые задачи
- [x] Рамка списка целей — рисуется поверх в `NativePaint` (U3), раскладка не меняется.
- [ ] Шкала редкости из превью: `Uncommon 6FD36B`, `Legendary FF8A1F` — когда появятся такие ассеты.
- [ ] Связи энергосети частично перекрываются спицами граней соседей (одна линия) — подумать о смещении дорожек.
- [ ] Остальные HUD-виджеты шаблона (`UI_Shooter`, `UI_Horror`) не переведены — не используются в игре.

---
_Сверено с кодом: 2026-12-23 (настройки), шрифт — 2026-12-17, остальное — 2026-12-10_
