# Мануал по API

Правила ведения — в [README.md](README.md). Точки входа систем и их контракты; точные сигнатуры — в заголовках
(`Source/TypicalShooter/Public/`). Начат 2026-12-23 с основных систем.

## Инвентарь — `InventoryComponent.h`
- **Изменения только на сервере:** `AddItem`, `RemoveItem`, `MoveItem`, `TransferItem`, `RotateItem`, `DestroyItem`.
- Стопки (`InventoryStacks`): `Add`, `RemoveUnit`, `Plan`; рост стопки приходит в `GetItemStateChangedDelegate`, не в событие раскладки.
- Занятая клетка при `TransferItem` меняет предметы местами, стопка того же предмета забирает сколько влезет. Между инвентарями предмет создаётся заново: старый
  указатель на `UInventoryItem` после переноса не использовать.
- Слоты и области (инвентарь персонажа): `SetSlots`, `OpenArea` — на сервере; открытые на старте — `UInventorySlotLayout::GetStartingAreas()`; `GetSlotLayout()` — `nullptr` у контейнеров.
- Клетки, которые временно не работают: `SetDisabledCells` — на сервере. Работает ли клетка сейчас — `CellOutage::IsWorking(Inventory, Location)`, а не `IsLocationInBounds`: тот отвечает, можно ли класть.
- Открыть область навсегда — `UInventoryAreasComponent::RequestOpen(область)` на машине игрока: сервер открывает, машина игрока сохраняет. `OpenArea` сам ничего не сохраняет.
- Поднять базовое питание слота навсегда — `USlotLevelsComponent::RequestUpgrade(слот)` на машине игрока, так же: сначала сервер, потом сохранение. На сервере только для забега — `UItemBuildComponent::UpgradeSlot`: `false` без слота или на последнем уровне.
  Можно ли положить предмет в клетку, спрашивать у `IsLocationInBounds` (есть и в `IItemsContainer_Model`), а не сравнивать с радиусом.
- UI и клиент просят через `RequestTransferItem`: дальше RPC контроллера, сервер проверяет доступ.
- Реакция на изменения — `GetLayoutChangedDelegate()`: одно событие на операцию. Несколько правок подряд обернуть в
  `FScopedLayoutBatch`. Поворот и другое состояние предмета — `GetItemStateChangedDelegate()`.
- [Inventory.md](../Features/Inventory.md)

## Предметы — `InventoryItemManifest.h`, `ItemFragment.h`, `Items/GameItemSettings.h`
- Свойства предмета — фрагменты: `GetFragmentOfType<T>()`. Новое свойство = новый наследник `FItemFragment`.
- Создавать фрагмент только как `TInstancedStruct<FItemFragment>::Make<FDerived>(Value)`: без типа он обрежется до базового.
- `Items/PowerResourceFragment.h` — батарея и душа: `PowerResource::IsOfKind(предмет, вид)`, `Count(инвентарь, вид)`; заряда у них нет.
- `Items/ItemTags.h` — что это за предмет: `Has(предмет или манифест, тег Item.Kind.*)`; у предмета их может быть несколько.
- Предметы, которые выдаёт сама игра: `GameItems::MakeBattery`, `MakeSoul`, `MakeJunk`; мусор по весам — `PickJunk`, веса — `GetJunkOdds`.
- [Items.md](../Features/Items.md)

## Базы и апгрейды — `ItemBuild/`
- `ItemUpgradeTree::Build(Items, Root, MaxDepth)`, затем `ItemBuildSolver::Solve(Items, Nodes, Settings, Supply)` — чистые функции;
  результат параллелен узлам, узел 0 — сама база. Фрагменты предметов должны пережить дерево: оно хранит указатели на них.
- `Supply` — питание слота для базы: `Slot.Supply.Get(уровень)`; без него база останется без базового питания.
  Что база отдаёт апгрейду, решает её выход: `FItemPort::Gives`.
- Свойство, которого у базы нет, вклад не создаёт. `FItemBuildValues::Get` для такого свойства даёт 0.
- `UItemBuildComponent` — готовые сборки слотов: `GetSlotBuild(Slot)` → `GetBase()`, `GetValues()`; индекс слота — как в раскладке.
  `Preview(раскладка)` считает сборки для другой раскладки, ничего не меняя; раскладку после переноса даёт `FInventoryMove::GetLayoutAfter`.
  `FindSlot(Role)` — первый слот роли. Указатели на сборку не хранить: после `GetBuildsChangedDelegate()` они недействительны.
- `ItemBuild/SlotHeatComponent.h` — нагрев по слотам: `AddHeat(Slot, Amount)` на сервере, `GetHeat` / `IsJammed` на любой машине.
  `GetJamDelegate` на сервере — слот заклинил или остыл после клина.
  `SetActiveCooling(Slot, Rate)` / `StopActiveCooling()` — сервер, охлаждается один слот.
  `GetRoom(Slot)` — сколько нагрева слот ещё примет до клина или перегрева.
  `PressOverheat(Slot)` — оверхит заклинившего слота, зовётся на машине игрока: окно проверяет она, сервер верит (`AcceptOverheat`).
  `CanOverheat(Slot)` — открыто ли окно, `HasOverheated(Slot)` — оверхит на этом клине уже был.
  `GetChangedDelegate()` сообщает о скачках; само остывание событий не шлёт, экран спрашивает `GetHeat`.
- `Shield/ItemShieldAbility.h` — щит предмета, пассивная абилка: `FindOn(ASC)`, `Absorb(урон)` на сервере возвращает то, что прошло. Урон мимо
  `IncomingDamage::Mitigate` его не касается.
- `ItemAbilities/JumpGameplayAbility.h` — прыжок персонажа или предмета, локально предсказанный: скорость (база атрибута
  `JumpVelocity`) и `JumpMaxCount` задаёт эта абилка, бонусы — эффектами поверх.
- `ItemAbilities/SlotAbilityComponent.h` — `AddBasicAbility(Role, Ability, InputId)` на сервере: абилка кнопки без предмета (может быть
  пустой); предмет, который работает в слоте роли, заменяет её своей.
- `ItemAbilities/DodgeGameplayAbility.h` — додж, абилка предмета, локально предсказанный; скорость в блюпринте, дистанция и нагрев у предмета.
  Триггеры `Item.Trigger.Dodge.Collision` и `Item.Trigger.Dodge.Pass`; сквозь врагов — особенность `Item.Trait.PassesEnemies`.
- `Loot/LootGenerator.h` — `Generate(ассет предмета, {уровень, seed, редкость})`: находка из `UItemDefinition`; одинаковые
  аргументы дают одинаковый предмет. Копия `Manifest` без генератора — типичный предмет. Новый модификатор
  редкости — ассет `ULootModifier` (раздел Item) и строка в `Modifiers` фрагмента `FLootVariety_ItemFragment` предмета.
- `FItemBuildValues::Parts` — из чего сложилось каждое число сборки: источник, узел дерева, прибавка или доля (`FItemValuePart`).
- `UItemDefinition::FindProblems()` — ошибки данных предмета текстом (только в редакторе). Новый фрагмент проверяет себя сам:
  переопределить `FItemFragment::FindProblems(предмет, список)`.
- `ItemBuild/ItemBuildText.h` — `Describe(текст, предмет)`: подставляет числа предмета вместо `{ИмяСвойства}`.
- `Shooting/HealthComponent.h` — `GetRescueDelegate()` на сервере: один ответчик на вопрос «здоровье кончилось, сколько оставить?»;
  0 — обычное опустошение. Сейчас отвечает абилка перерождения.
- `GameLoop/ItemRebirthAbility.h` — пассивная абилка предмета перерождения: `IsReady()` — спасёт ли она от смертельного удара сейчас. Новый вид
  платы предметом — блюпринт с другим `Resource` и выходом с этим тегом у предмета.
- `Shooting/ShotVolley.h` — `ShotVolley::Fire(стрелок, FShotVolley)`: один выстрел любого оружия (сервер); `FireFrom` — то же из точки, `GetRoom` — сколько
  снарядов связки стрелка ещё могут выпустить. `FBurstSchedule` — когда
  пора стрелять, без мира и таймеров.
- `Shooting/ShotDamage.h` — `FShotDamage`: числа по типам и теги `Damage.Trait.*` (`HasTrait`), доходят до получателя урона.
- `Shooting/ShotExplosion.h` — `FShotExplosion::Explode(World, Center, Curse, Source)`: взрыв чего угодно (сервер): урон и толчок `Push` от центра; без радиуса или
  поведения ничего не делает; `Source` (из чего взрыв) не ранит. Новый вид взрыва — наследник `FExplosionBehavior`.
- `Weapons/ActiveWeaponComponent.h` — оружие в руках: `GetActiveSlot`, `SelectAt(место в ряду)`, `Step(±1)`; команды можно звать и на
  клиенте, событие — `GetChangedDelegate`. Абилку оружия в руках выдаёт `UWeaponAbilityComponent`, вручную её не давать.
- **Абилка предмета** — наследник `UItemAbility` (`ItemAbilities/ItemAbility.h`), выдавать с предметом в `SourceObject`.
  - Чтение: `GetItemProperty`, `HasItemTrait`, `GetUpgrades(Role)`, `GetUpgradeProperty`, `GetItemState`; инвентарь —
    `GetItemInSlot`, `GetNeighbors`, `FindItems(роль, особенность или вид)`.
  - Событие `OnTrigger(FItemTrigger)` — что случилось со снарядом или слотом предмета: вид `Item.Trigger.*`, точка, нормаль, направление, цель, величина.
    Только на сервере и пока предмет работает. Своё событие абилка собирает `MakeTrigger(вид, величина)` и отправляет `Tell`.
  - `FireLinked(оружие, точка, направления, кого не задевать)` — выстрел оружием у выхода «оружие», на сервере. Отвечает, сколько снарядов
    вылетело; 0 — не подключено, не хватает питания или исчерпан бюджет. Ничего не греет: нагрев добавляет вызвавший (`AddHeat`).
    Событие `FireFrom` переопределяет абилка, которая стреляет не снарядами. `GetDirectionsAround(ось, сколько)` — направления по кругу.
  - `UItemAttackAbility` — готовая атака оружия: снаряд, рисунок и вид взрыва в блюпринте, числа из сборки. `TriggerFlightTime` и
    `TriggerEveryShots` включают триггеры времени полёта и каждого N-го выстрела.
  - `AShotProjectile::GetEventDelegate` — попадание, взрыв, убийство и предел снаряда (`FShotEvent`), на сервере. Урон с ответом «убил ли» —
    `IShotDamageReceiver::DealDamage`.
  - Новый вид заменяемого поведения: наследник `FItemBehavior` (`ItemBuild/ItemBehavior.h`), в абилке —
    `GetBuildValues()->FindReplacement<Вид>()`, `nullptr` = замены нет.
  - `AbsorbItem(тег Item.Kind.*)` — на сервере забрать одну штуку у своего выхода с этим `FItemPort::Resource`; `nullptr` — нечего.
    `FindResource(тег)` — что там лежит, без изменений.
    Абилка, которая без такого предмета не работает, называет его в `GetNeededResource()` — боевой HUD покажет, что его нет.
  - Команды сервера возвращают, вышло ли: `AddHeat`, `SetItemState`, `ConsumeItem`.
  - События: `OnBuildChanged`, `OnItemStateChanged`, `OnRemovedFromSlot`. Числа не запоминать надолго: читать в момент действия.
- Кто этим пользуется: [ItemUpgrades.md](../Features/ItemUpgrades.md).

## Лут — `Loot/`
- `ULootTable::Roll(уровень, seed, редкость, закрытые роли)`; роли даёт `LootAreas::GetClosedRoles(World)` (закрыто для всей
  группы) или `UInventoryComponent::GetClosedRoles()` (для одного игрока).
- `ULevelRewardContainers::PickContainer(место, seed)` (`LevelGen/`): класс контейнера для места уровня; `LevelRewards::SpawnContainer` его
  ставит, таблица — у самого контейнера.
- `AItemsContainer::OpenFor(игрок)` — на сервере: что он находит внутри, первый раз бросает личное содержимое; `GetInventoryFor(игрок)` — то же без
  броска, на любой машине (`nullptr` — ещё не открыт или не пришёл). Не брать `InventoryComponent` контейнера напрямую: с таблицей он пуст.
- `InventoryAccess::IsAllowed(игрок, инвентарь)` — проверка сервера перед любым переносом, поворотом, забором.
- Взвешенный выбор — `WeightedRandom::PickIndex` (`INDEX_NONE`, если весов нет).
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

### Станции на уровне — `LevelGen/Rooms/LevelRoomStations.h`, `LevelRoomWalk.h`
- `LevelRoomStations::Place(...)` — чистый выбор мест, одинаковый на всех машинах: помечает куски скоса `bStation`. `Spawn` ставит
  станции в слоты, только сервер. `LevelRoomWalk::GetSteps(Layout, FromCells)` — сколько клеток идти до каждой клетки через двери,
  которые открываются сами.
- `UServiceRobotComponent::Skip(Target)` — дороги нет: цель отпущена и не выбирается `RetryTime` секунд.
- [ServiceRobots.md](../Features/ServiceRobots.md), [ChamferKinds.md](../Features/ChamferKinds.md)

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
- `ALevelKeyCard`: сервер — `HangOn(крепление, пол арены)` до `FinishSpawning`, `Fall`, `Take`; `GetStates()` — к нему привязывают то, что карта открывает; `GetCardState`,
  событие `OnCardStateChanged`. `UKeyCardMountComponent`: `GetLetGoDelegate` — босс отпускает карту (может сказать повторно), `FindIn(класс)` — есть ли крепление.
  `KeyCardLanding::Find` — место на полу арены (`ALevelArena::GetCardFloor`), всегда что-то возвращает.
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
- Своя цель вместо ближайшего игрока: `AEnemyCharacter::ChooseTarget`, недостижимую отдают в `SkipTarget`; `bFightsInGroup = false` — вне группы, без токена и ролей. Узлы дерева без ролей — `EnemyWalkTreeNodes.h`:
  `Go To Target`, `Wander`, `Has Target`.
- Огонь только с жетоном координатора; `SetEnemyLevel` — до BeginPlay (отложенный спавн).
- [EnemyTactics.md](../Features/EnemyTactics.md), [EnemyCoordination.md](../Features/EnemyCoordination.md)

## НеоПлазма — `NeoPlasma/`
- `ANeoPlasmaCore::Drop(World, Class, Place, Velocity, DamageScale)` — сервер: ядро выпадает на пол; дальше живёт само.
- `UHandsComponent` (`Carry/`, на персонаже): `Take(Thing)`, `PutDown()`, `Drop()` — сервер; `RequestPutDown(Pawn)` — с клиента, ложь = руки пусты; `GetCarried()`, событие
  `OnHandsChanged` — на всех машинах. Носить можно любой актор с `ICarriable`; актор с `ICarriableHolder` по E отдаёт такие вещи из себя по одной и принимает
  обратно. `CanUse(Pawn, Target)` — сделает ли E что-нибудь с целью сейчас (на любой машине), `UseOn(Pawn, Target)` — сервер: взять, вынуть или вставить. Способность, которой нужны руки, блокируется тегом `CarryTags::State_HandsFull`.
- `FNeoPlasmaBlast::Explode(Holder, Center, DamageScale, Source)` — сервер: общий взрыв с толчком (`Push`) и лужа; `Holder` не ранит. Числа — в `BP_NeoPlasmaCore`.
- `UPlasmedEffect::Give(Actor, Status, Source)` — сервер: повесить или продлить статус «в неоплазме». «Есть ли он» — тег `NeoPlasmaTags::State_Plasmed` у ASC, на любой машине.
- `FNeoPlasmaBattery` — ядра внутри хозяина (контейнер, бак босса): `Fill()` на сервере до начала игры, `TakeOut`, `PutIn`, `Spend`. Хозяин реплицирует её и показывает изменения сам.
- `ANeoPlasmaContainer` — контейнер на уровне; вид — в блюпринте: `OnCoresChanged(CoresLeft, bInstant)`, `OnExploded(bInstant)` на каждой машине.

## Толчок — `Push/`
- `FPush::ApplyTo(Target)` — сервер: единственный способ толкнуть кого угодно. Враг принимает по числам своего типа (`UPushableComponent`), другой персонаж и предмет с физикой — целиком. Не звать `LaunchCharacter`.
- `UTSCharacterMovementComponent::SetOwnVelocity` / `GetOwnVelocity` — скорость персонажа без идущих толчков. Кто задаёт скорость сам (рывок, полёт), пишет её сюда, а не в `Velocity`. `StopMovementImmediately` останавливает так же: только собственное движение.
- `UPushableComponent::StunAtOnce` — сервер: оглушить сразу, мимо накопленного, сопротивления и защиты; `false`, если уже оглушён, мёртв или неуязвим.
- `FHitPush` (`Push/HitPush.h`) — толчок и оглушение, которые несёт удар: `ApplyTo(цель, направление)` сам зовёт `FPush`, `Scale` ослабляет. Поле `Push` у `FShotVolley`, `FProjectileShotParams` и `FShotExplosion`; пустое ничего не делает.
- `FPush::Stun` — оглушение самого удара; копится вместе с непринятым толчком. Оглушён ли враг — `UEnemyStaggerComponent::IsStunned` (тег `Enemy.State.Stunned`, на всех машинах); он же всегда и `IsStaggered`.
- `UPushRelayComponent` — сообщает клиенту толкнутого игрока, что толчок начался и как далеко зашёл; зовёт его сам `FPush::ApplyTo`.
- Подробности — [PushAndStun.md](../Features/PushAndStun.md).

## Появление и исчезновение — `Materialization/`
- `UMaterializationComponent` на любом акторе: `Appear()` и `Vanish()` — только сервер, `false`, если проход уже идёт или актору нельзя исчезать. `Appear` можно звать до `BeginPlay` (отложенный спавн).
- `GetPass()` — идёт ли проход, пока круг не дошёл до верха. `OnStarted(проход, прошло)` и `OnDone(проход)`. После `Vanish` актор удаляется сам.
- Враг: `AEnemyCharacter::GetMaterialization()`; пока `GetPass()` не `None`, он неуязвим и ничего не делает. `OnHitBlocked(место, направление)` — на каждой машине, выстрел в него ничего не сделал.
- `UGasDamageReceiverComponent::GetProtection()` — кто отвечает «выстрелы сейчас ничего не делают», на каждой машине; `IShotDamageReceiver::IsProtected()` — спросить. Такое попадание приходит в `GetHitBlockedDelegate()`.
- Для вида: `GetProgress()` — насколько круг прочерчен, поднялся и погас (0…1); `GetBodySize()` — середина пола, радиус и высота актора: цилиндр корня, если он сталкивается, иначе габариты того, что сталкивается или видно. Сообщить о попадании в любого актора — `MulticastHitBlocked` (сервер).
- Кто создаёт врага посреди боя, зовёт `AEnemyCharacter::AppearInCircle()` до `FinishSpawning`: тип, который приходит на ком-то, пускает через круг того. `UEnemyMaterializationComponent::RideIn(круг)` — враг сидит на хозяине
  этого круга и ждёт его появления, как своего; `IsHeld()` — ждёт ли враг сейчас.
- `AOfficeWorker::GetMaterialization()` — круг сотрудника; убрать его с надписью — `UOfficeWorkerLayOffComponent::LayOff()` (сервер), перед уходом звучит `Leaving`.
- Времена и класс круга (`Circle Class`) общие: Project Settings → Game → Materialization. Круг компонент ставит сам, у актора для вида нужна только `MF_Materialize` в материалах.
- Прикреплённые акторы (`GetAttachedActors`, на любую глубину) проходят круг вместе с хозяином. Удаляется после `Vanish` только хозяин: прикреплённый открепляется и остаётся в мире невидимым.
  Убрать его или оставить решает его владелец — по `OnDone(Vanish)` или `OnDestroyed` хозяина.
- [Materialization.md](../Features/Materialization.md)

## Сотрудники офиса — `OfficeWorkers/`
- `OfficeWorkerLooks::Pick(Kit, HandSet, Seed)` — облик из набора `UOfficeWorkerKit`; одинаковые набор, заданное руками и сид дают одинаковый облик на любой
  машине. `HandSet`: `None` значит «без этой части», отсутствие слота — «случайно».
- `UOfficeWorkerKit::FindPart(слот, имя)`, `GoTogether(...)` — часть и правила сочетаний.
- `AOfficeWorker::PickLook(сид)`, `SetActivity(занятие)` — только сервер; облик и занятие видны на всех машинах. `GetLook()`, `GetActivity()`, `GetPartMesh(слот)` —
  на любой. Занятие должно быть ассетом: созданное на лету клиент не узнает.
- `AOfficeWorker::SetNeckGlowing(bool)` — только сервер: вставки шейного импланта светятся на всех машинах; `IsNeckGlowing()` — на любой. Крепить к шее — к мешу
  тела (`GetPartMesh(Body)`), сокет `GetKit()->Neck.PortSocket`.

## Кровь — `Blood/`
- `UBloodSettings::GetRules()` — все числа крови одним ассетом; null, если проект его не задал.
- `UBloodPuddleSubsystem::Spill(From, Portions)` — только сервер: кровь на пол под точкой; `false`, если пола нет. `GetPuddles()` — лужи, старшая первой. `ABloodPuddle::Drink(Wanted)` — выпить, пустая лужа исчезает.
- `UBloodTankComponent` — бак: сервер `Add` / `TakeAll`, на всех машинах `GetPortions`, `IsFull`, `GetChangedDelegate`.
- Кто должен кровоточить, получает `UBleedingComponent` (нужны ASC и `UHealthAttributeSet`). Отнять здоровье, не пролив крови, — `UHealthComponent::Lose`.
- `UHealthAttributeSet::GetHurtDelegate()` — сервер: сколько здоровья отнял урон и теги этого урона (`Damage.Trait.*`).

## Хлам — `Scrap/`
- `UScrapPileSubsystem::Leave(количество, откуда, поворот)` — сервер: хлам падает на пол, доливает груды рядом, из остатка делает новые. `false` — пола нет. 1 — полная груда. `GetPiles` — что лежит.
- `UScrapPileSubsystem::LeaveHeaps(количество, места, поворот)` — сервер: хлам одного тела поровну по нескольким местам; свои груды могут касаться друг друга, чужие раздвигаются. Не легла ни одна — `false`.
- `AScrapPile::GetAmount` — на любой машине; `Take(сколько)` — сервер: забрать до стольких, отвечает, сколько вышло; пустая груда пропадает сама, ссылку после этого не держать.
- `UEnemyDeathComponent::OnFall` — на каждой машине: убит в воздухе и падает; потом придёт `OnDown`. Кто подписался поздно, спрашивает `IsFalling`, `IsDown`.
- Сколько хлама в роботе — `UEnemyDeathComponent::Scrap`. Где ляжет его груда — `FallsTo` (от места робота, в его осях); `GetFallShift` — на любой машине после `OnDown`: насколько тело за время падения должно съехать из-за стены или края.
- `HeapsAside` — ещё места груд: `Scrap` делится поровну между ними и `FallsTo`. `OnRemainsLeft` / `AreRemainsLeft` — на каждой машине: груды легли, а тело осталось (`bBodyStays`), его вид пора убрать.
- `UEnemyTankComponent::LiesAt` — где бак ложится после смерти хозяина; `SlideAside(Share)` сдвигает его туда от места в клипе, `GetFallShift` — на сколько (считает сервер).
- `FloorSearch::FindRoomAside(мир, откуда, куда, глубина, место)` — какую часть пути можно пройти, чтобы там был тот же пол и хватало места.
- [DeathEffects.md](../Features/DeathEffects.md)

## Переработка — `Recycling/`
- `UCargoComponent::Add(вид, количество)` — сервер: сколько влезло; `TakeAll` опустошает. `GetChangedDelegate` — на всех машинах.
- `ICargoReceiver` — куда сдают груз: `Accepts`, `IsFree`, `Absorb(робот)` (сервер; `false` — не взял), место отсека и въезда. Робот после `Absorb` принадлежит приёмнику.
- `ARecyclingStation`: события блюпринта `OnProcessingStarted(прошло, bInstant)`, `OnProcessingFinished`, `OnRunsLeftChanged` — на всех машинах; `IsLocked`, `GetRunsLeft`, `GetTray` (сервер).
- `UServiceRobotComponent::ChooseStation(груз)` — сервер: куда идти сдавать, `nullptr` — некуда или уже ждёт рядом; `LeaveStation` освобождает место; `GetDockPhase` — для анимации.
- `UServiceRobotAlertComponent` (`Enemies/ServiceRobots/`): `Provoke(игрок)` — сервер: робот и роботы рядом обижены; `IsAttacking` — на всех машинах, `GetAttackingChangedDelegate` сообщает о смене; `GetFoe` — сервер.
- `UCargoCellsComponent` показывает груз мешами владельца сам; `UGivenBonesSubsystem::HasBone(человек)` / `TakeBone` — сервер: одна кость с человека за уровень, у игрока — и после новой жизни.
- Станция на арене: класс в `ULevelEncounter::Stations`; места даёт `LevelRoomStations::Place` (чистая функция, одинаково на всех машинах), ставит `Spawn` (сервер). Мирный враг в `ULevelEncounter::Enemies` — только с `MaxAlive`.

## Сюжет — `Story/`, `Meta/MetaProgressSubsystem.h`
- `UMetaProgressSubsystem::AddStoryEvent(тег)` — событие случилось: сразу в сохранение этого игрока, повтор ничего не меняет.
  `GetStoryEvents()` — что уже случилось.
- `GetInventoryAreas()` / `AddInventoryArea` / `ClearInventoryAreas` — только сохранение; инвентарь забега меняет `UInventoryAreasComponent`. Так же `GetSlotLevels()` / `SetSlotLevel` / `ClearSlotLevels`, забег — `USlotLevelsComponent`.
- `StoryComics::FindForEvent(тег)` — комикс события или `nullptr`; `UComicScreenComponent::Play(комикс, OnFinished)` показывает его игроку этой
  машины. `OnFinished` приходит один раз, закрывает экран (`Close`) тот, кто его открыл.
- `URunSession::GetChapter()` — глава забега, только на сервере. Уровень забега брать через `RunLevels::ForChapter`, а не из `Levels` напрямую.

## Стиль UI — `UI/Style/HudStyle.h`
- Цвета, шрифты и рамки — `HudStyle::Color`, `Font`, `FrameBrush`, `CellBrush`, `ButtonStyle`; свои цвета в виджетах не заводить.
- Виджет HUD с данными пешки — наследник `UPawnHudWidget`.
- `UEnemyBarsSubsystem::Track(Enemy)` / `Forget` — полосы над любым актором с `IHealth_Model`, на каждой машине. Что показать сейчас, отвечает `FEnemyBars` по времени сервера.
- `IStun_Model::GetHudStun()` — оглушение врага на любой машине: `FHudStun` отвечает по времени сервера (`IsStunned`, `IsGuarded`, `GetBuildup`, `GetStunLeft`, `IsLit`).
- `ActorStencil::Set(Actor, Value)` — метит видимое тело в custom stencil для контура постобработки: 1 — выбранный предмет, `Stunned Stencil` — оглушённый, 0 — снять.
- `ServerClock::Now(World)` — часы сервера, одинаковые на всех машинах; в мире без состояния игры — время мира.
- `UPlayerOptions::Get()` — что игрок этой машины выбрал в меню; сеттеры сразу сохраняют в `GameUserSettings.ini`.
- [HudStyle.md](../Features/HudStyle.md)

## Тесты — `Private/Tests/`
- PIE: `TestMaps::StartPIE(TestMaps::Sandbox)`, мир — `PIETestWorld.h`; клавиши — `InputTestKeys.h`; сеть —
  `NetPIETestSettings.h`.
- [Testing.md](../Testing.md)

---
_Сверено с кодом: 2027-01-01_
