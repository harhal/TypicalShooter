# Предметы и фрагменты

**Статус:** ✅ Описание предмета через набор фрагментов: вид и описание, теги, стопки, роли и выходы, лут.
`FGrid_ItemFragment::Size` не учитывается, каждый предмет занимает одну клетку.

> **Генераторы удалены (2026-12-21, [RemoveGenerators.md](RemoveGenerators.md)).** Коммандлеты `-run=Apply*Content` /
> `ImportHudAssets` и их `.cpp`, упомянутые ниже, больше не существуют: ассеты, которые они создали, правятся руками в
> редакторе. Упоминания — история того, как ассеты появились.

## Что это
Предмет описывается не классом, а **манифестом** — списком независимых фрагментов (данные-компоненты).
Новое свойство предмета = новый тип фрагмента, без наследования классов предметов.

## Как устроено
- [`FInventoryItemManifest`](../../Source/TypicalShooter/Public/InventoryItemManifest.h) — массив
  `TInstancedStruct<FItemFragment>`. Задаётся в редакторе (например, в `ItemsManifest` контейнера).
- [`FItemFragment`](../../Source/TypicalShooter/Public/ItemFragment.h) — базовый фрагмент с опциональным
  `FragmentTag` (GameplayTag), чтобы различать несколько фрагментов одного типа.
  - `FGrid_ItemFragment` — `Size` (размер на сетке; задел, не используется).
  - `FStack_ItemFragment` — `MaxCount`: сколько штук лежит в одной клетке.
  - `FTags_ItemFragment` — что это за предмет: теги `Item.Kind.*` (мусор, хром, душа, батарея, предохранитель).
  - `FFuse_ItemFragment` — предохранитель: клетки вокруг не отключаются ([IchorAndBomb](IchorAndBomb.md) R26).
  - `FItemBuild_ItemFragment` — роли, свойства, выходы, вклады и абилка ([ItemUpgrades](ItemUpgrades.md)).
  - `FLootVariety_ItemFragment` — что в предмете меняет находка ([LootGeneration](LootGeneration.md)).
  - `FInfo_ItemFragment` — `DisplayName`, `Description`, `Icon` (данные для UI).
- Поиск фрагментов: `GetFragmentOfType<T>()` — первый фрагмент типа `T` (или наследника);
  `GetFragment<T>(Tag)` — первый с точным совпадением тега.
- `ManifestItem(Outer)` создаёт [`UInventoryItem`](../../Source/TypicalShooter/Public/InventoryItem.h) —
  runtime-экземпляр, хранящий копию манифеста (`FInstancedStruct`, реплицируется) и реализующий
  `IInventoryItem_Model` для UI. Без `FInfo_ItemFragment` имя/описание пустые, иконка — пустая кисть.
- `GetItemCount()` — количество в стопке, предел задаёт `FStack_ItemFragment` ([Inventory](Inventory.md), «Стопки»).

## Настройка контента
Готовый предмет — ассет `UItemDefinition` (`/Game/Items/Definitions`), двойной клик открывает редактор предмета; новый —
Content Browser → Add → Items → Item ([ItemUpgrades](ItemUpgrades.md), «Редактор предмета»). Предмет прямо в контейнере — элемент
`ItemsManifest` с фрагментами. Иконки — `/Game/Items/Icons/Common/Common/Common`, ставятся в самих предметах
([HudStyle.md](HudStyle.md)).

## Тесты
`TypicalShooter.Inventory.Core.ManifestFragments`, `TypicalShooter.Inventory.Core.ItemModel`
([InventoryCoreTest.cpp](../../Source/TypicalShooter/Private/Tests/InventoryCoreTest.cpp)).

## Ограничения и грабли
- `TInstancedStruct<FItemFragment>::Make(DerivedLvalue)` срезает до базового типа — писать
  `Make<FDerived>(Value)`.

## Открытые задачи
- [ ] Учитывать `FGrid_ItemFragment::Size` (многоклеточные предметы на гекс-сетке).
- [ ] Откуда в мире берутся души и батареи, кроме контейнеров и магазина.

---
_Сверено с кодом: 2026-12-31_
