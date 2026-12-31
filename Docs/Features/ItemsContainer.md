# Контейнеры предметов в мире

**Статус:** ✅ Контейнеры на уровне заполняются на сервере и открываются по E.

## Что это
Актор в мире (ящик, тайник), в котором лежат предметы. Подходишь, жмёшь E — открывается его сетка рядом
с инвентарём игрока.

## Как устроено
- [`AItemsContainer`](../../Source/TypicalShooter/Public/ItemsContainer.h):
  - `SphereCollision` — объект канала `ECC_GameTraceChannel2` («PlayerInteraction»), отвечает Overlap
    только на этот канал; по ней его находит [взаимодействие](Interaction.md).
  - `InventoryComponent` — хранит предметы ([Inventory.md](Inventory.md)).
  - `ItemsManifest` — массив `FInventoryItemManifest` (как `FInstancedStruct`), задаётся в редакторе.
- Контейнер реплицируется: награда, появившаяся во время игры, видна всем. `ItemsManifest` читает только сервер, клиентам он не уходит.
- Два вида содержимого: без `LootTable` — общее (`InventoryComponent`), с ней — своё у каждого игрока, бросается при первом открытии
  ([LootGeneration](LootGeneration.md), «Личное содержимое»). Что видит игрок — `GetInventoryFor(игрок)`.
- В `BeginPlay` на сервере (у личного содержимого — при открытии) каждый непустой манифест превращается в предмет и кладётся по гекс-спирали
  (`UHhGridFunctions::MakeHexAxialCoordFromSpiral(i)`: центр, затем кольца). Пустые элементы массива пропускаются.
  Лог: `LogTypicalShooter: <имя>: placed N of M manifest items`.
- Случайный лут ([LootGeneration.md](LootGeneration.md)): если задан `LootTable`, после ручного манифеста при открытии на сервере
  кладутся предметы `LootTable->Roll` в первые свободные клетки (`FindFreeLocation`); `LootSeed = 0`
  — каждый раз новый seed. Не поместившиеся — Warning `... loot items did not fit`.
- Реализует `IPlayerInteractive` (тип взаимодействия `Open`) и `IItemsContainer_Model`, пробрасывая
  модель в свой `InventoryComponent` — поэтому UI может принимать сам контейнер как модель.

## Настройка контента
`Content/Items/Blueprints/Common/Common/Common/BP_ItemsContainer`.
Наследники `BP_Container_Weapons` / `Upgrades` / `Gear` — виды контейнеров наград ([LootGeneration](LootGeneration.md) R12).
Два экземпляра на `Lvl_FirstPerson` с тестовыми предметами. Радиус сферы задаётся в экземпляре/BP.

## Тесты
Косвенно — `TypicalShooter.Inventory.UIFlow` (открытие контейнера, в сетке видны все предметы).
`TypicalShooter.Loot.Container.*` — наполнение из лут-таблицы.

## Открытые задачи
- [x] Забирать / класть предметы: drag & drop, Take / Take All, `ServerTransferItem` / `ServerTakeItems` —
  [InventoryUI](InventoryUI.md), [Inventory](Inventory.md).

---
_Сверено с кодом: 2026-12-31; открытые задачи — 2026-12-16_
