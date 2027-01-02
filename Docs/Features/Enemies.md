# Враги: стрелки, волны, ИИ на StateTree

**Статус:** ✅ Работает (влито в `main`): на `Lvl_FirstPerson` волны врагов-стрелков держат дистанцию, стреляют
по игроку при линии видимости и умирают; в забеге игрок смертен ([GameLoop](GameLoop.md)), вне
забега здоровье восстанавливается. По сети проверены только знаки атак типов и попадания в уязвимые зоны.

## Что это
Первые враги арены. Враг — персонаж с GAS-здоровьем и той же атакой снарядами, что у игрока, только слабее.
Он держится на расстоянии от игрока и стреляет, когда видит его. Враги приходят волнами из спавнера: следующая
волна — после гибели всей предыдущей. Поведение — StateTree; все живые враги зарегистрированы в «директоре»
мира — точке будущей координации (кто стреляет, кто куда встаёт).

## Требования

**Здоровье игрока**
- R1. У игрока GAS-здоровье (`UHealthAttributeSet`) и GAS-получатель урона: снаряды врагов его ранят.
- R2. Игрок пока бессмертен: при нуле здоровье сразу восстанавливается до максимума (как у манекена), в лог
  пишется «поражение». Настоящая смерть — отдельная фича.
- R3. HUD показывает здоровье игрока «Health: текущее / максимум».

**Враг**
- R4. `AEnemyCharacter` (ACharacter): свой ASC, здоровье, GAS-получатель урона, набор атрибутов атаки, дуло
  `Muzzle`. Снаряды игрока его ранят.
- R5. Атака врага — та же `UAttackGameplayAbility` (основной слот) со снарядами; базовые параметры задаются
  в классе врага (`AttackStats`: урон, скорость снаряда, очередь, интервалы) и по умолчанию слабее игрока. Боеприпасы
  и сборки предметов врагу не нужны.
- R6. При нуле здоровья враг умирает: перестаёт стрелять и двигаться, сообщает о смерти (делегат / BP-событие)
  и исчезает.

**Поведение**
- R7. Цель врага — ближайшая живая пешка игрока.
- R8. Враг держится в полосе дистанций [`MinDistance`, `MaxDistance`] от цели: ближе — отходит, дальше —
  подходит, внутри — стоит (с небольшим случайным смещением точки, чтобы не стоять в одной линии). Движение — по
  навмешу.
- R9. Враг всегда поворачивается к цели и стреляет, только если есть линия видимости от дула до цели
  (трасса `Visibility` не упирается в стену или другого врага); без видимости — прекращает огонь и подходит ближе.
- R10. Поведение собрано в StateTree (`ST_Enemy_<Тип>`) из C++-задач; логика задач — в тестируемых функциях /
  компонентах, задачи — тонкие обёртки.
- R13. (Решено 2026-12-26, [EnemyBehaviorTrees.md](EnemyBehaviorTrees.md).) Поведение каждого типа врага, включая его особую атаку, лежит в дереве поведения —
  ассете, который правится руками в редакторе. Дерево решает, что и когда делать, и работает вместе с GAS: действия выполняют
  способности, условия и паузы выражены тегами, откатами и эффектами.

**Координация (задел)**
- R11. Все живые враги регистрируются в подсистеме мира `UEnemyDirectorSubsystem` (появление / смерть); через
  неё враг находит цель. Сама координация (очереди на стрельбу, распределение позиций) — позже.

**Волны**
- R12. `AEnemyWaveSpawner` на уровне: список волн (класс врага × количество), точки появления (вокруг спавнера в
  радиусе или заданные точки), задержка перед волной. Следующая волна — через задержку после гибели всех врагов
  текущей; после последней волны список повторяется (или, без зацикливания, спавнер «зачищен» — для сгенерированных
  уровней, см. `LevelGeneration.md` R15). Спавн — только на сервере. Спутников волны не ждут ([BloodAndLeech](BloodAndLeech.md) R10a).

**Шаблон**
- R13. Шаблонные C++-классы NPC (`Variant_Shooter/AI`: `ShooterNPC`, `ShooterAIController`, `ShooterNPCSpawner`,
  `ShooterStateTreeUtility`, `EnvQueryContext_Target`) удалены вместе с ассетами, которые без них не работают;
  контент, ставший неиспользуемым, перечислен как кандидат на удаление в
  [ContentCleanup.md](../ContentCleanup.md).

**Контент**
- R14. На `Lvl_FirstPerson` есть навмеш и спавнер волн; враг — `BP_Enemy` (манекен UE из шаблона), контроллер —
  `BP_EnemyAIController`, дерево — в `Behavior` врага.

**Вне рамок:** смерть и респавн игрока; анимации стрельбы, звуки, VFX; лут с врагов; разные типы врагов и
укрытия; координация группы (только задел R11); сетевая проверка; урон врагов друг другу специально не
запрещается (R9 не даёт стрелять через своих).

**Открытые вопросы:** нет.

## План итераций
- [x] 1. Удалить шаблонные NPC-классы и зависимые ассеты, составить список кандидатов на удаление (R13) —
  проверка: сборка, все тесты, `CompileAllBlueprints`
- [x] 2. Здоровье игрока и бессмертие (R1, R2) — тест: `TypicalShooter.Enemies.Health.*`, `.PlayerHealth.CharacterIsImmortal`
- [x] 3. Текст здоровья и виджет `UHealthCounterWidget` (R3) — тест: `TypicalShooter.Enemies.UI.HealthText`
  (сам виджет в `BP_HUD` ставится в итерации 11 — нужен открытый редактор)
- [x] 4. `AEnemyCharacter`: здоровье, урон, атака с базовыми параметрами (R4, R5) — тест: `TypicalShooter.Enemies.Character.*`
- [x] 5. Смерть врага (R6) — тест: `TypicalShooter.Enemies.Character.Dies*`
- [x] 6. Огонь только при линии видимости (R9) — тест: `TypicalShooter.Enemies.Combat.*`
- [x] 7. Выбор точки в полосе дистанций (R8) — тест: `TypicalShooter.Enemies.Positioning.*`
- [x] 8. `UEnemyDirectorSubsystem`: регистрация, поиск цели (R7, R11) — тест: `TypicalShooter.Enemies.Director.*`
- [x] 9. `AEnemyAIController` + задачи StateTree (цель, держать дистанцию, стрелять) (R8–R10) — тест:
  `TypicalShooter.Enemies.Controller.*` (логика задач); сами задачи в дереве — PIE-тест итерации 11
- [x] 10. `AEnemyWaveSpawner` (R12) — тест: `TypicalShooter.Enemies.Spawner.*`
- [x] 11a. `ST_Enemy` генерируется из кода коммандлетом `BuildEnemyStateTree` (в MCP StateTree-ассеты только читаются)
  — тест: `TypicalShooter.Enemies.Behavior.TreeCompiles`
- [x] 11. Контент: `HealthCounter` в `BP_HUD`, `BP_Enemy`, `BP_EnemyAIController`, `ST_Enemy`, навмеш и спавнер на `Lvl_FirstPerson` (R14) —
  тест: `TypicalShooter.Enemies.Flow` (PIE: волна появляется, дерево ведёт игрока, враги держат дистанцию и ранят
  игрока, враг у стены отходит от подошедшего игрока по навмешу, после гибели волны приходит следующая)

## Как устроено
- Здоровье — [`UHealthComponent`](../../Source/TypicalShooter/Public/Shooting/HealthComponent.h) (общий для игрока и врагов):
  на сервере в `BeginPlay` выставляет `Health` / `MaxHealth` = `MaxHealth` в `UHealthAttributeSet` ASC владельца
  (набор и ASC создаёт сам актор); при падении здоровья до нуля один раз считает «поражение» и шлёт
  `OnDepleted` / `GetDepletedDelegate()`. `bRefillWhenDepleted` — на следующем тике восстановить здоровье (игрок пока
  бессмертен, R2), иначе остаётся на нуле (враг умирает по событию).
- Игрок (`ATypicalShooterCharacter`): `UHealthAttributeSet` + `UHealthComponent` (`bRefillWhenDepleted`) +
  `UGasDamageReceiverComponent`.
- HUD — [`UHealthCounterWidget`](../../Source/TypicalShooter/Public/UI/Widget/HealthCounterWidget.h) (как счётчик
  патронов): текст [`HealthDisplay::FormatHealth`](../../Source/TypicalShooter/Public/Shooting/HealthDisplay.h)
  по формату из Project Settings → HUD Style (`HealthFormat`) — «Health: 73 / 100».
- Враг — [`AEnemyCharacter`](../../Source/TypicalShooter/Public/Enemies/EnemyCharacter.h): `UTS_GAS` (Minimal) +
  `UHealthAttributeSet` + `UAttackAttributeSet`, `UHealthComponent` (60, без восстановления), `UGasDamageReceiverComponent`,
  дуло `Muzzle` у капсулы (50 вперёд, 50 вверх). На сервере в `BeginPlay` выставляет базу основного слота из `AttackStats`
  (по умолчанию: очередь 3 × 0.15 с, пауза 1.5 с, 2500 см/с, 4 физ., конец огня 5000, разброс 0.5° за выстрел до 2°,
  спад 4°/с — его уменьшает кривая точности уровня противника, [Run](Run.md)) и выдаёт `AttackAbility`
  (`GA_PrimaryAttack`) с InputID `PrimaryAttack`. `SetFiring(true/false)` — «зажать / отпустить» атаку
  (`AbilityLocalInputPressed/Released`): пока зажато, абилка повторяет очереди. У `CharacterMovement` включено RVO-избегание
  (`bUseRVOAvoidance`, радиус учёта 400, вес 0.5): следование по пути пешек не видит, и стоящий на пути союзник иначе
  навсегда останавливал врага.
- **Коллайдеры на костях** (`Enemies/EnemyHitBodies.h`, общее правило для всех врагов): снаряды и трассы `Visibility` ловит не
  капсула, а физический ассет меша — его тела следуют за костями. Выстрел сквозь пустой угол капсулы пролетает мимо, выстрел в
  выступающую ногу попадает. Капсула остаётся для движения, навмеша и расстояний. `Apply` в `BeginPlay` на каждой машине настраивает
  меш сам, что бы ни стояло в блюпринте; поза обновляется, даже если врага не видно (выделенный сервер). Части тела вне скелета
  (или у врага без него) — `UEnemyBodyPartComponent`, часть может быть щитом ([BossCentaur](BossCentaur.md)). Нет ни того ни другого — попадания
  ловит капсула. Мёртвое тело снаряды не ловит, и рэгдолл тоже: его профиль коллизии `Ragdoll` пропускает канал `Projectile`
  (`DefaultEngine.ini`), поэтому хитмаркера по убитому нет, а у добившего выстрела он есть. Исключение — баки с ядрами на спине
  убитого босса ([BossCentaur](BossCentaur.md)).
- Смерть врага (`Die`, сервер, по `UHealthComponent::GetDepletedDelegate`): отпускает атаку и отменяет абилки,
  останавливает движение, выключает коллизию капсулы и меша, отцепляется от контроллера, шлёт `OnDied` /
  `GetDiedDelegate()`, на каждой машине вызывает событие блюпринта `OnBodyDied` (погасить огни) и умирает по-своему — сгорает, рассыпается или, пока ему не сделали клип, падает рэгдоллом ([DeathEffects](DeathEffects.md)) — и исчезает через `DeathLifeSpan` или, с `Body Stays`, лежит до конца уровня (`BP_Enemy`: 5 с,
  по умолчанию 0.1 с). Мёртвый враг не стреляет (`SetFiring` игнорируется).
- Решение стрелять — `CanShootAt(Target)`: цель в пределах конца огня основной атаки и трасса `Visibility` от дула до
  центра цели ничего не задевает (или задевает саму цель); `UpdateFiring(Target)` = `SetFiring(CanShootAt(Target))`.
  Тело врага (без меша — капсула) блокирует `Visibility`: прицел игрока останавливается на враге, а враги
  перекрывают линию огня друг другу.
- Куда встать — [`EnemyPositioning::ChooseStandPoint`](../../Source/TypicalShooter/Public/Enemies/EnemyPositioning.h)
  (`FEnemyStandQuery`): по горизонтали внутри полосы [Min, Max] и цель видна — стоять; иначе точка на середине полосы
  (без видимости — на её ближнем крае) со стороны врага, повёрнутая вокруг цели на случайный угол в пределах
  `JitterDegrees` (20°; без видимости — `FlankDegrees` 60°, чтобы зайти с другого угла), на высоте самого врага.
  `ChooseReachableStandPoint` — то же, но точка должна пройти проверку (контроллер проецирует её на навмеш); иначе она
  поворачивается вокруг цели дальше (±30°…180°) — враг у стены отходит вбок, а не в стену. Каждая отвергнутая точка
  пробуется ещё и на высоте цели: цель может стоять на платформе. Если координатор выдал
  сектор (`SectorYaw`), точка строится от него и не выходит за его пределы — см. [EnemyCoordination.md](EnemyCoordination.md).
- Директор — [`UEnemyDirectorSubsystem`](../../Source/TypicalShooter/Public/Enemies/EnemyDirectorSubsystem.h)
  (`UWorldSubsystem`): враг регистрируется на сервере в `BeginPlay` и снимается при смерти и в `EndPlay`;
  `GetEnemies()` — живые враги, `FindTargetFor(Enemy)` — пешка ближайшего живого игрока (`EnemyPrey::FindLiving`). Он же
  координирует группы врагов по цели (роли, сектора, токены атаки) — см. [EnemyCoordination.md](EnemyCoordination.md).
- Контроллер — [`AEnemyAIController`](../../Source/TypicalShooter/Public/Enemies/EnemyAIController.h) (у врага
  `AIControllerClass`, `AutoPossessAI = PlacedInWorldOrSpawned`): `UStateTreeAIComponent` без автозапуска; при захвате
  пешки ставит в него `Behavior` (ассет StateTree) и запускает, при отпускании — останавливает. Шаги поведения:
  `UpdateTarget` (цель от директора + `SetFocus` — враг поворачивается и целится в центр цели), `UpdateFire`
  (стреляет, только если держит токен атаки группы и `CanAttack(Target)`), `UpdatePosition(FEnemyStandSettings)` (выбирает
  точку `ChooseReachableStandPoint` с видимостью от `CanShootAt` и идёт туда `MoveToLocation` по навмешу; без навданных —
  по прямой (в Verbose-логе — если пути по навмешу нет); новую точку — только по причине, см.
  [EnemyTactics.md](EnemyTactics.md) R1). Точку пропускает `AcceptStandPoint`: проекция на навмеш (без навданных — любая), а затем
  вокруг точки должно хватать места капсуле (радиус +10 см): никаких пересечений с `WorldStatic` / `WorldDynamic`, пешки не
  в счёт. Без этого точка у самой стены давала врагу вклиниться в геометрию уровня и застрять. Если директор координирует врага, полоса берётся из роли, а точка — из сектора
  (`EnemyRoleStand::Apply`); `Min/MaxDistance` из `FEnemyStandSettings` работают только без координации. `StopCombat`
  отдаёт токен. Подробности — [EnemyCoordination.md](EnemyCoordination.md).
- Задачи StateTree — [EnemyStateTreeTasks.h](../../Source/TypicalShooter/Public/Enemies/EnemyStateTreeTasks.h) (категория
  «Enemy», контекст — `AIController`): `Enemy: Track Target`, `Enemy: Shoot When Visible` (на выходе отпускает атаку),
  `Enemy: Keep Distance` (параметры `FEnemyStandSettings`: полоса 800–1600, разброс 20° / 60°, на выходе останавливается).
  Все бегут бесконечно — кладутся в одно состояние и работают параллельно.
- Деревья — `/Game/Enemies/AI/Common/Common/Common` (схема StateTree AI Component), правятся руками в редакторе StateTree;
  какое у кого, задаёт `Behavior` в блюпринте противника ([EnemyBehaviorTrees.md](EnemyBehaviorTrees.md)). Стрелки —
  `ST_Enemy_Shooter`: Root {Track Target, Shoot When Visible} → `Staggered` / `Position` (вложенное `ST_Enemy_Positioning`).
  `ST_Enemy_Positioning`: Combat → по состоянию на роль (`Pressure` / `Flank` / `Cover`, условие
  `Enemy: Has Role`) и `Free`, в каждом Keep Distance (схема — в [EnemyCoordination.md](EnemyCoordination.md)); контекст
  задач и условий привязывается автоматически по типу.
- Волны — [`AEnemyWaveSpawner`](../../Source/TypicalShooter/Public/Enemies/EnemyWaveSpawner.h) (сервер): `Waves` (список
  `FEnemyWaveEntry` = класс × количество; задаётся на спавнере, в коде пусто), первая волна через `FirstWaveDelay`,
  следующая — через `WaveDelay` после гибели (или уничтожения) последнего врага текущей, после последней — снова первая.
  С `bLoopWaves = false` гибель последней волны вызывает (один раз) `OnAllWavesCleared` / `GetAllWavesClearedDelegate()`,
  `IsCleared()`; спавнер без волн зачищается через `FirstWaveDelay` (подписчики успевают подключиться). Уничтоженный
  спавнер уничтожает своих живых врагов и спутников, если их не забрали (`TakeCompanions`) (пересборка сгенерированного уровня). Врагов он создаёт отложенно и до их
  `BeginPlay` задаёт `EnemyLevel` (по умолчанию 1): уровень растит здоровье, урон, точность, темп и скорость
  ([забег](Run.md), `UEnemyLevelSettings`).
  Точки появления — `SpawnPoints` по очереди, иначе случайная точка в круге `SpawnRadius` вокруг очередной из
  `SpawnLocations` (координаты, по очереди), иначе вокруг спавнера (над точкой на
  полвысоты капсулы, случайный поворот). Случайную точку спавнер пробует до 30 раз, пока капсула не поместится без
  пересечения с `WorldStatic` / `WorldDynamic` и с другими пешками: рождённого поверх союзника движок выталкивает, иногда
  за пределы круга. Если в толпе свободной точки нет, годится любая вне геометрии. На `Lvl_FirstPerson` круг заходил в заднюю стену, и враг рождался застрявшим
  в ней. `OnWaveStarted(WaveIndex)`, `GetWaveIndex` / `GetWavesStarted` / `GetAliveCount`.
  Консольная переменная `TypicalShooter.Enemies.Waves 0` — спавнеры, начавшие игру, волн не запускают (отладка; PIE-тесты
  не про врагов выключают волны через [EnemyWavesTestGuard.h](../../Source/TypicalShooter/Private/Tests/EnemyWavesTestGuard.h)).

## Настройка контента
Дерево поведения правим в редакторе StateTree: у каждого типа своё, общая часть — `ST_Enemy_Positioning`. Параметры полосы дистанций — `FEnemyStandSettings` задачи
Keep Distance в состояниях дерева. `TypicalShooter.Enemies.Behavior.TreeCompiles` проверяет, что дерево готово к запуску
и содержит состояния, на которые опираются контроллер и тесты.

Ассеты — `Content/Enemies`:
- `Blueprints/BP_Enemy` (от `AEnemyCharacter`): меш `SKM_Manny_Simple` + `ABP_Unarmed` (Z −90, Yaw −90),
  `AIControllerClass = BP_EnemyAIController`. Здоровье — компонент `Health`, атака — `Attack Stats` / `Attack Ability`.
- `Blueprints/BP_Enemy_Enforcer` (от `AEnemyCharacter`, все числа свои: правки `BP_Enemy` его не касаются): те же
  поведение и оружие, другое тело — робот HR-ENF/07 (`SKM_Enforcer`). Перекраска тела
  (`bTintBodyMesh`) и детали `Look` у него выключены. Меш — на `SK_Mannequin`, все анимации манекена подходят; своих костей у
  хвоста нет, он жёстко держится за таз. Яркость свечения робота — `EmissiveStrength` в `MI_Enforcer`.
- **Голова Enforcer** — уязвимая зона, при убийстве в неё лопается. Шлем — отдельный меш (`Head`, `SM_Enforcer_Head`), срез шеи с
  обрывками проводов — второй (`NeckStump`, `SM_Enforcer_NeckStump`, скрыт, пока голова цела); `SKM_Enforcer` — тело без головы.
  Функция `SetUpHead` (Construction Script) крепит оба к кости `HeadBone`, а уязвимую зону — к шлему (`HeadSpotOffset`), поэтому
  зона следует за анимацией. `HandleWeakSpotHit` на сервере ставит реплицируемую `HeadBurst`, если попадание в голову
  убило; `OnRep_HeadBurst` на каждой машине прячет шлем, показывает срез и создаёт эффекты: `BP_Enforcer_HeadBurst`
  (осколки шлема, физика только с окружением) и `BP_ElectricArcs` (дуги и вспышка; малые искрят на срезе `StumpSparkTime`
  секунд). Взрыв только для вида, урона не наносит. Убийство в тело голову не трогает. Кубик-маркер зоны у
  Enforcer нет, как и вспышки с искрами от попадания (`bCrosshairOnly` у уязвимой зоны): голову выделяют рога и визор, о попадании сообщает
  только прицел.
- Физический ассет нового тела: по телу на каждую крупную кость, подогнанные к мешу (не меньше пяти). Генератор Unreal не
  делает фигуры меньше 0.5 единицы: у скелета с масштабом костей 100 он даёт капсулы по 70 см, размеры задаются руками.
- `Blueprints/BP_EnemyAIController` (от `AEnemyAIController`): общий контроллер; дерево — `Behavior` в блюпринте противника.
- `AI/ST_Enemy_*` — деревья поведения (см. выше).

Уровень `Lvl_FirstPerson`:
- `NavMeshBounds_Arena` — на всю арену (центр (0, 0, 300), масштаб 22 × 22 × 8). Навмеш строится в рантайме:
  `DefaultEngine.ini` → `[/Script/NavigationSystem.RecastNavMesh] RuntimeGeneration=Dynamic` (уровень с OFPA, запечённых
  навданных нет).
- `EnemyWaveSpawner_Back` в (−1500, 0, 0) — за спиной игрока у дальнего края: волны 2 / 3 / 4 `BP_Enemy_Enforcer`, первая через
  2 с, следующие через 3 с, радиус появления 300.

HUD: `BP_HUD` → `HealthCounter` (`UHealthCounterWidget`), левый нижний угол (отступ 40), авторазмер.

Отладка: `TypicalShooter.Enemies.Waves 0` в консоли до старта PIE — арена без врагов.

## Тесты
[EnemiesHealthTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesHealthTest.cpp) (мир без PIE):
`TypicalShooter.Enemies.Health.StartsFull`, `.RefillsWhenDepleted`, `.StaysDepleted`,
`TypicalShooter.Enemies.PlayerHealth.CharacterIsImmortal` (компоненты на CDO персонажа).
[EnemiesHealthDisplayTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesHealthDisplayTest.cpp): `TypicalShooter.Enemies.UI.HealthText`.
[EnemiesCharacterTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesCharacterTest.cpp) (мир с полом, фикстура
[EnemiesTestFixture.h](../../Source/TypicalShooter/Private/Tests/EnemiesTestFixture.h)): `TypicalShooter.Enemies.Character.Defaults`,
`.TakesDamage`, `.FiresWhileFiring` (очереди по манекену, после отпускания новых снарядов нет).
[EnemiesDeathTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesDeathTest.cpp): `TypicalShooter.Enemies.Character.DiesAtZeroHealth`,
`.DiesAndStopsFiring`.
[EnemiesHitBodiesTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesHitBodiesTest.cpp) (все враги с мешем):
`TypicalShooter.Enemies.HitBodies.FitTheMesh`, `.ShotThroughTheCapsuleCornerMisses`, `.ShotAtABoneWoundsOnce`, `.FollowThePose`,
`.DeadBodyStopsNoShots`, `.RagdollStopsNoShots`, `.DeadBodyGivesNoHitMarker` (у добившего выстрела маркер есть),
`.WithoutABodyTheCapsuleTakesShots`.
[EnemiesEnforcerHeadBurstTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesEnforcerHeadBurstTest.cpp):
`TypicalShooter.Enemies.Enforcer.HeadKillBurstsHead` (в том числе сосед не получает урона), `.BodyKillKeepsHead`,
`.HeadHitOnlyMovesCrosshair`.
[EnemiesCombatTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesCombatTest.cpp): `TypicalShooter.Enemies.Combat.FiresWithLineOfSight`,
`.WallBlocksFire`, `.AllyBlocksFire`, `.OutOfRange`.
[EnemiesPositioningTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesPositioningTest.cpp): `TypicalShooter.Enemies.Positioning.InsideBandStays`,
`.TooCloseBacksOff`, `.TooFarApproaches`, `.NoLineOfSightApproaches`, `.TurnsAwayFromUnreachablePoints`, `.OnTopOfTarget`.
[EnemiesDirectorTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesDirectorTest.cpp): `TypicalShooter.Enemies.Director.RegistersLiveEnemies`,
`.NearestPlayerTarget`.
[EnemiesControllerTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesControllerTest.cpp) (мир с навигационной системой
 без навмеша — `EnemiesTest::AddNavigation`): `TypicalShooter.Enemies.Controller.PossessesSpawnedEnemy`, `.TracksAndShootsTarget`,
`.KeepsDistance` (слишком близко → отходит в полосу и там стоит).
[EnemiesStandClearanceTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesStandClearanceTest.cpp):
`TypicalShooter.Enemies.Controller.StandPointClearOfWalls` (точка в 10 см от стены отвергается и поворачивается вокруг цели;
без проверки получалось 30 см при радиусе капсулы 34).
[EnemiesSpawnerTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesSpawnerTest.cpp): `TypicalShooter.Enemies.Spawner.FirstWaveAfterDelay`,
`.NextWaveWhenAllDead` (и повтор списка), `.ClearedWithoutLoop`, `.NoWavesClearAfterDelay`, `.UsesSpawnLocations`, `.UsesSpawnPoints`, `.DisabledByConsoleVariable`, `.AvoidsLevelGeometry` (блок
закрывает половину круга появления: из 20 врагов ни один не внутри; до исправления — 7), `.AvoidsOtherPawns` (половину круга занимает чужая пешка: 10 волн
по 4 врага появляются на свободной половине и не дальше `SpawnRadius`).
[EnemiesAvoidanceTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesAvoidanceTest.cpp): `TypicalShooter.Enemies.Movement.AvoidsStandingAlly`
(враг обходит союзника, стоящего на прямой к цели; без RVO застревал в 6.7 м от неё).
[EnemiesBehaviorTreeTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesBehaviorTreeTest.cpp): `TypicalShooter.Enemies.Behavior.TreeCompiles`.
[EnemiesFlowTest.cpp](../../Source/TypicalShooter/Private/Tests/EnemiesFlowTest.cpp) — PIE `TypicalShooter.Enemies.Flow` на
`Lvl_FirstPerson`: первая волна, дерево ведёт игрока, враг в полосе дистанций своей роли (±150), игрок ранен, игрок
телепортируется в 3 м от врага у стены — враг отходит по навмешу (до ближнего края полосы своей роли − 150), волна убита —
приходит следующая. Пишет в лог состояние навмеша и
движения отходящего врага. Остальные PIE-тесты выключают волны (`EnemyWavesTestGuard`).

Видео: [RecordingEnemyKillTest.cpp](../../Source/TypicalShooter/Private/Tests/RecordingEnemyKillTest.cpp) —
`TypicalShooterRecordings.EnemyKill` (вне наборов `TypicalShooter.`): PIE с фиксированным шагом 1/30 с, игрок
разворачивается к ближайшему врагу первой волны и расстреливает его, каждый кадр — в `Saved/Recordings/EnemyKill/`.
Запуск — только в редакторе с рендерингом (не `-NullRHI`), затем ffmpeg (кадр — всё окно редактора, вьюпорт вырезается
`crop`; координаты зависят от раскладки окна):
`UnrealEditor.exe <uproject> "-ExecCmds=Automation RunTests TypicalShooterRecordings.EnemyKill;Quit" -unattended -nopause`,
`ffmpeg -framerate 30 -i Saved/Recordings/EnemyKill/frame_%04d.png -vf crop=1160:604:4:134 -c:v libx264 -pix_fmt yuv420p EnemyKill.mp4`.

## Ограничения и грабли
- Внутри сплошного блока (платформы) тоже есть навмеш: проекция точки с нижнего этажа попадает на него, а не на верх блока,
  и проверка места её отвергает. Поэтому враг ближнего боя под платформой с игроком раньше стоял на месте
  («holds where it stands» в логе `LogTypicalShooter Verbose`) — теперь точка пробуется и на высоте цели
  (`TypicalShooter.Enemies.Positioning.ReachesTargetOnPlatform`).
- В «голом» тестовом мире нет навигационной системы: `MoveToLocation` не стартует даже по прямой. Тесты движения
  вызывают `EnemiesTest::AddNavigation` (система без навданных — прямые перемещения работают).
- StateTree-тулсет Unreal MCP только читает деревья: они правятся руками в редакторе.
- Капсула шире 35 см переводит врага на сетку боссов ([BossCentaur](BossCentaur.md)), где узких проходов нет: такому типу размер агента задаётся в
  блюпринте (`Character Movement` → `Nav Agent Props`, `Update Nav Agent with Owners Collision` выключен).
- При загрузке уровня `LogNavigation` предупреждает «Recreating dtNavMesh instance» — сохранённый `RecastNavMesh` пуст,
  навмеш пересобирается в рантайме (динамическая генерация); безвредно.
- Враги не различают «своих»: снаряд врага ранит другого врага, если тот влезет на линию огня после выстрела
  (`CanShootAt` проверяет линию только в момент решения стрелять).
- RVO учитывает только агентов с избеганием (враги). Игрок к ним не относится, так что врага на пути через игрока
  останавливает обычная коллизия капсул.

## Открытые задачи
- [ ] R13: спроектировать и перенести поведение типов врагов в деревья поведения вместе со способностями GAS (отдельная фича).
- [x] Координация группы через `UEnemyDirectorSubsystem` — роли, сектора, токены атаки: [EnemyCoordination.md](EnemyCoordination.md).
- [x] Анимации стрельбы, оружие в руках, смерть рэгдоллом — [Locomotion](Locomotion.md), этап 1.
- [x] Неуязвимость во время появления: враг неуязвим, пока круг не дошёл до макушки, — [Materialization.md](Materialization.md), R10.
- [ ] Звук и VFX.
- [x] Разные типы врагов: мусорщик, имп-дрон, кастер, баффер, призыватель — [EnemyTactics](EnemyTactics.md).
- [x] Видимая реакция на урон у всех типов: [EnemyHitReactions.md](EnemyHitReactions.md).
- [ ] Хвост `SKM_Enforcer` не качается: нужны свои кости и физика.
- [ ] Проверить врагов по сети: движение и снаряды на клиенте. Знаки атак типов и попадания в уязвимые зоны на клиенте
  уже покрыты (`Enemies.Types.Flow`, `Enemies.WeakSpots.Flow`, listen server).

---
_Сверено с кодом: 2026-12-08 (высота точки — 2027-01-02, спутники волны — 2027-01-01, точки появления спавнера — 2026-12-16, числа в блюпринтах — 2026-12-23, тело Enforcer, голова и свой родитель Enforcer, коллайдеры на костях — 2026-12-25, ImpSecurity удалён — 2026-12-27, рэгдолл пропускает снаряды — 2027-01-01); открытые задачи — 2026-12-16_
