# Мануал по API

Правила ведения — в [README.md](README.md). Точки входа систем и их контракты; точные сигнатуры — в заголовках
(`Source/TypicalShooter/Public/`). Начат 2026-12-23 с основных систем.

## Инвентарь — `InventoryComponent.h`
- **Изменения только на сервере:** `AddItem`, `RemoveItem`, `MoveItem`, `TransferItem`, `RotateItem`, `DestroyItem`.
- Занятая клетка при `TransferItem` меняет предметы местами. Между инвентарями предмет создаётся заново: старый
  указатель на `UInventoryItem` после переноса не использовать.
- UI и клиент просят через `RequestTransferItem`: дальше RPC контроллера, сервер проверяет доступ.
- Реакция на изменения — `GetLayoutChangedDelegate()`: одно событие на операцию. Несколько правок подряд обернуть в
  `FScopedLayoutBatch`. Заряд и другое состояние предмета — `GetItemStateChangedDelegate()`.
- [Inventory.md](../Features/Inventory.md)

## Предметы — `InventoryItemManifest.h`, `ItemFragment.h`, `Items/GameItemSettings.h`
- Свойства предмета — фрагменты: `GetFragmentOfType<T>()`. Новое свойство = новый наследник `FItemFragment`.
- Создавать фрагмент только как `TInstancedStruct<FItemFragment>::Make<FDerived>(Value)`: без типа он обрежется до базового.
- Предметы, которые выдаёт сама игра: `GameItems::MakeBattery`, `MakeSoul`, `MakeJunk`.
- [Items.md](../Features/Items.md)

## Энергосеть — `PowerGrid/`
- `PowerGridSolver::Solve(Nodes)` — чистая функция; узлы и результат связаны индексами.
- `UPowerGridComponent`: `GetSolution()`, `GetUsableReceiver(Slot)` (есть питание **или** заряд),
  `GetPowerGridChangedDelegate()`. Пересчитывается сама по событиям инвентаря.
- Трата зарядов — `PowerSourceCharge::SpendForUse`, `SpendReceiverCharge`.
- [ItemPowerGrid.md](../Features/ItemPowerGrid.md), [PowerSources.md](../Features/PowerSources.md)

## Лут — `Loot/`
- `LootGenerator::Generate(Template, {Level, Seed, Rarity})`: один сид — один предмет.
- Взвешенный выбор — `LootRandom::PickWeightedIndex` (`INDEX_NONE`, если весов нет).
- [LootGeneration.md](../Features/LootGeneration.md)

## Генерация уровня — `LevelGen/`
- `LevelRooms::Generate(Params, Seed, MaxAttempts, OutLayout)` — чистая функция; `false` — ни одна попытка не удалась.
- `LevelRooms::PlaceBossArena(Layout, Params, Random)` — арена босса по ядру, подальше от входа, ещё без двери; `INDEX_NONE` — не помещается.
- `LevelRooms::LayCorridorTo(Layout, Request, Random)` — кратчайшие коридоры (с лестницами) до проходимой клетки стоящего блока; `false` —
  пути нет, раскладка не тронута.
- Случайность — только из `LevelSeeds::MakeStream(Seed, Name)`: иначе клиент построит другой уровень.
- Новый тайл берёт клетки через `FLevelCellOccupancy`; объект в слоте клеток не занимает.
- Тайл — класс-наследник `ALevelTileActor`; его данные (`TileRole`, у ядер `Cells`) читать с CDO: `FLevelTileSetEntry::LoadTile`,
  без спавна. Выбор тайла — `LevelTiles::Pick(Set, Query, Seed)`: возвращает мягкую ссылку на класс, ничего не загружая.
- Слоты и точки префаба без спавна — `LevelSlots::Collect(Class)`, `LevelTilePoints::Collect(Class)`.
- [TileActor.md](../Features/TileActor.md), [LevelRooms.md](../Features/LevelRooms.md), [TileOccupancy.md](../Features/TileOccupancy.md)

### Двери и другие объекты с поведением — `LevelGen/Rooms/LevelDoor.h`, `LevelPawnZone.h`
C++ хранит состояние и правила, поведение пишется в блюпринте ([Conventions](../Conventions.md)).
- `ALevelDoor` (с рамой, [TileActor](../Features/TileActor.md) R15): стена вокруг прохода — меши под компонентом `Frame`, тему и материал
  стиля даёт `SetLook` на сервере, красится только рама (`GetThemedPart`).
- `ALevelDoor`: команды сервера `RequestOpen` / `RequestClose` / `BreakThrough` возвращают, вышло ли; события
  `OnTileStateChanged`, `OnOpenChanged`, `OnBecameDestructible` приходят на все машины. Список — в
  [NoConstantsInCode](../Features/NoConstantsInCode.md).
- Код уровня управляет дверью через `SetState` (до `FinishSpawning`), `SetArenaLocked` и связи
  питания `GetStates()->AddSource`; о мешах и размерах не знает.
- `AArenaPuzzleTrigger`: команда `RequestCount`, события `OnUsed` (сервер), `OnCountedChanged`, `OnTileStateChanged`. `ALevelMechanism`:
  события `OnPoweringChanged`, `OnTileStateChanged`; элемент кладёт `InsertElement`.
- `ALevelCover`: `FitWall` ставит меш на место стенки, команда `Break` (разрушаемое), `Smash` (тяжёлый удар ломает всё, кроме
  колонны: `ISmashable`), события `OnShapeChanged`, `OnBroken`; `GetFootprints` — стенки сверху.
  `ALevelShopOffer`: события `OnSold`, `OnTileStateChanged`; `SetOffer` до `FinishSpawning`.
- `ALevelElevatorCab`: `StartRide` — сервер, `OnRideChanged`, `GetShaftScroll`. `ALevelExit`: команда `RequestUse`, события
  `OnUsed`, `OnDestinationChanged`, `OnTileStateChanged`, `OnWaitingChanged`. `UHudStyleLibrary::GetHudColor` — палитра HUD для графов.
- `ALevelKeyCard`: `GetStates()` — его источник приносит карту, а к нему привязывают то, что карта открывает; `GetCardState`, событие
  `OnCardStateChanged`.
- `ULevelTilePartsLibrary::ShowParts` (узел `Show Parts`) — показать или убрать всё, что висит под компонентом, вместе с коллизией.
- `ULevelTilePartsLibrary::ShowMaterial` (узел `Show Material`) — материал в цветах темы уровня; в C++ то же делает `FLevelThemeColors::ApplyTo`.
- `LevelObjectLamps` — ряды ламп блюпринта: `ShowState` (своё состояние), `FollowSources` (питание), `GetStateRows`, `GetPowerRows`.
- `LevelPawnZone::SetUp / Contains / Touches` — зоны, которые чувствуют только пешек; их форма задаётся в блюпринте.

## Враги — `Enemies/`
- Новый тип: наследник `AEnemyCharacter` (роли, укрытия, знаки, зоны), дерево в `Behavior`, абилки в `Abilities`.
- Атака: наследник `UEnemyAbility` — команды `BlueprintCallable` для графа, `CanReach`, `OnStarted` / `OnEnded(bBroken)`, `TickUse`, `Break`; ждать
  телеграф — `UEnemyTelegraphTask::TelegraphAndWait`, бросок по прямой — `UEnemyDashTask::DashAndWait`
  (`FEnemyDash`: разгон и торможение по желанию; `Finish` — остановить раньше). Сервер: `UEnemyAbilitiesComponent` — `Use` / `CanUse` / `IsUsing` / `Cancel` по
  тегу из `EnemyTags`. Подробности — [EnemyBehaviorTrees.md](../Features/EnemyBehaviorTrees.md).
- Попадания ловит физический ассет меша (`EnemyHitBodies::Apply`), капсула — только пока меша нет.
- Зона, деталь облика или луч на кости: `UEnemyWeakSpotComponent::BodyBone`, `FEnemyLookPart::Bone`, `UEnemyBeamComponent::StartBone`; в C++ —
  `EnemyBodyBone::Find` (место кости от капсулы в исходной позе).
- Анимации призывателя и кастера: `UEnemyBodyStateComponent` — `OnStateChanged(NewState, bInstant)`, `GetState`, `OnHit(Direction, Damage)`, на всех машинах;
  `Follow(Ability)` — только сервер, каждый кадр: состояние следует за абилкой, сбиванием и смертью. Баффера: `UBufferBodyComponent` — `OnReactionChanged(NewReaction, bInstant)`, `GetReaction`, `IsLinked`, тот же `OnHit`
  (общий предок `UEnemyBodyHitsComponent` есть у каждого врага, `AEnemyCharacter::GetBodyHits`; свой наследник подставляет `SetDefaultSubobjectClass("Body")`). Клип и качание выбирает анимационный блюпринт;
  качание поверх готовой позы — слой `HitLayer` этого компонента ([EnemyHitReactions.md](../Features/EnemyHitReactions.md)).
- Призванный миньон: `AEnemyCharacter::ArriveSummoned` (сервер, сразу после появления) — тип переопределяет, если появляется не сразу готовым.
- Огонь только с жетоном координатора; `SetEnemyLevel` — до BeginPlay (отложенный спавн).
- [EnemyTactics.md](../Features/EnemyTactics.md), [EnemyCoordination.md](../Features/EnemyCoordination.md)

## НеоПлазма — `NeoPlasma/`
- `ANeoPlasmaCore::Drop(World, Class, Place, Velocity, DamageScale)` — сервер: ядро выпадает на пол; дальше живёт само.
- `UHandsComponent` (`Carry/`, на персонаже): `Take(Thing)`, `PutDown()`, `Drop()` — сервер; `RequestPutDown(Pawn)` — с клиента, ложь = руки пусты; `GetCarried()`, событие
  `OnHandsChanged` — на всех машинах. Носить можно любой актор с `ICarriable`; актор с `ICarriableHolder` по E отдаёт такие вещи из себя по одной и принимает
  обратно. `CanUse(Pawn, Target)` — сделает ли E что-нибудь с целью сейчас (на любой машине), `UseOn(Pawn, Target)` — сервер: взять, вынуть или вставить. Способность, которой нужны руки, блокируется тегом `CarryTags::State_HandsFull`.
- `FNeoPlasmaBlast::Explode(Holder, Center, DamageScale, Source)` — сервер: общий взрыв и лужа; `Holder` не ранит. Числа — в `BP_NeoPlasmaCore`.
- `FNeoPlasmaBattery` — ядра внутри хозяина (контейнер, бак босса): `Fill()` на сервере до начала игры, `TakeOut`, `PutIn`, `Spend`. Хозяин реплицирует её и показывает изменения сам.
- `ANeoPlasmaContainer` — контейнер на уровне; вид — в блюпринте: `OnCoresChanged(CoresLeft, bInstant)`, `OnExploded(bInstant)` на каждой машине.

## Сюжет — `Story/`, `Meta/MetaProgressSubsystem.h`
- `UMetaProgressSubsystem::AddStoryEvent(тег)` — событие случилось: сразу в сохранение этого игрока, повтор ничего не меняет.
  `GetStoryEvents()` — что уже случилось.
- `StoryComics::FindForEvent(тег)` — комикс события или `nullptr`; `UComicScreenComponent::Play(комикс, OnFinished)` показывает его игроку этой
  машины. `OnFinished` приходит один раз, закрывает экран (`Close`) тот, кто его открыл.
- `URunSession::GetChapter()` — глава забега, только на сервере. Уровень забега брать через `RunLevels::ForChapter`, а не из `Levels` напрямую.

## Стиль UI — `UI/Style/HudStyle.h`
- Цвета, шрифты и рамки — `HudStyle::Color`, `Font`, `FrameBrush`, `CellBrush`, `ButtonStyle`; свои цвета в виджетах не заводить.
- Виджет HUD с данными пешки — наследник `UPawnHudWidget`.
- [HudStyle.md](../Features/HudStyle.md)

## Тесты — `Private/Tests/`
- PIE: `TestMaps::StartPIE(TestMaps::Sandbox)`, мир — `PIETestWorld.h`; клавиши — `InputTestKeys.h`; сеть —
  `NetPIETestSettings.h`.
- [Testing.md](../Testing.md)

---
_Сверено с кодом: 2026-12-23_
