# Игровой цикл: лобби → забег → возврат

**Статус:** ✅ влито в `main` (лобби-заглушки, меню паузы с Clock out, забег, смерть, возврат; сеть проверена PIE).

> **Генераторы удалены (2026-12-21, [RemoveGenerators.md](RemoveGenerators.md)).** Коммандлеты `-run=Apply*Content` /
> `ImportHudAssets` и их `.cpp`, упомянутые ниже, больше не существуют: ассеты, которые они создали, правятся руками в
> редакторе. Упоминания — история того, как ассеты появились.

## Что это
Полный цикл игры. Игрок начинает в **лобби** — хабе штаб-квартиры. Там можно побегать, заглянуть на станции (магазин
мета-прогресса, гардероб, NPC, архив документов, доска контрактов — пока заглушки) и сесть в **лифт**, который
начинает [забег](Run.md) в случайном биоме первого яруса ([биомы](RunBiomes.md)). Смерть в забеге (или отъезд с
последнего уровня) возвращает в лобби.

## Термины
Весь цикл говорит языком корпоративного контракта персонажа:
- **Основной контракт** — задание забега: пройти его до конца.
- **Изменение условий контракта** — победа в забеге (команда уехала с последнего уровня).
- **Продление условий контракта** (CONTRACT TERMS EXTENDED) — поражение (погибли все игроки).
- **Контракт выполнен** — только о **побочном** контракте, взятом и закрытом в рамках одного забега (побочные
  контракты — вне рамок фичи). Основной контракт «выполненным» не бывает: его условия только меняются.
- **Разорвать контракт** — финальная мета-цель игры (через много забегов; вне рамок фичи).

## Требования

### Лобби
- R1. **Карта** `Lvl_Lobby` (серые заготовки, [без вложений в облик](../ArtDirection.md)) — карта игры по умолчанию
  (`GameDefaultMap`). Собирается коммандлетом один раз, дальше наполняется руками.
- R2. **Правила лобби** (свой режим игры): персонаж ходит, прыгает, бегает; атак нет (без стартового снаряжения и
  приёмников), инвентарь (Tab / View) не открывается, волн противников нет. Руки пустые: без модели оружия, боевой HUD
  (здоровье, источники, слоты, прицел) скрыт.
- R3. **Станции** — объекты взаимодействия (E / X, общий список целей): магазин мета-прогресса, гардероб, NPC, архив
  документов, доска контрактов. У каждой своё действие в строке списка (TRADE / CUSTOMIZE / TALK / READ / REVIEW) и
  имя. Взаимодействие открывает экран станции; его закрывают B / правая кнопка / E или выход из радиуса.
- R4. **Экран-заглушка**: заголовок станции и «Скоро». Стиль — [HUD style](HudStyle.md). Пока экран открыт, он
  держит игрока как инвентарь: персонаж стоит, курсор виден, боевой HUD, прицел, список целей и контур цели скрыты.
- R5. **Магазин мета-прогресса** показывает мета-валюту игрока и пустой список («Пока нечего купить»).
- R6. **Мета-прогресс** хранится в сохранении (`USaveGame`, локально у каждого игрока): мета-валюта (пока 0, никто её
  не начисляет). Загружается при запуске игры, сохраняется при изменении.
- R7. **Доска контрактов** показывает один основной контракт: «Пройти забег и добиться изменения условий контракта» (текст, без
  наград и условий).
- R8. **Лифт старта забега**: как кабина выхода — ждёт, пока внутри все игроки, затем все переходят на `Lvl_Rooms`
  (клиенты вместе с хостом), передавая новый случайный сид забега.

### Старт забега
- R9. `Lvl_Rooms` берёт сид забега из параметров перехода; без него (запуск карты напрямую в PIE) — случайный, как сейчас.
- R10. Первый уровень забега — случайный биом **первого яруса** (по весам первой записи `DA_Run_Default`): с разными
  сидами выпадают все биомы яруса и только они.
- R11. Каждый забег начинается со стартового снаряжения (`BP_FirstPersonCharacter.StartingItems`); ничего из прошлого забега не переносится.

### Смерть и конец забега
- R12. **Смерть**: в забеге здоровье игрока не восполняется; на нуле игрок погибает — тело падает (ragdoll), ввод
  атак и движения отключается, состояние «погиб» реплицируется.
- R13. **Наблюдение**: погибший смотрит за живыми игроками (переключение между ними — те же клавиши, что выбор цели).
- R14. **Поражение**: когда погибли все игроки — у всех экран «Условия контракта продлены», через `RunEndDelay`
  секунд (5) все переходят в лобби.
- R15. **Победа**: отъезд с последнего уровня — комикс завершения главы, потом лобби ([ChapterEnding](ChapterEnding.md) R8–R12); без комикса —
  экран «Условия контракта изменены», через `RunEndDelay` все переходят в лобби
  (вместо немедленного нового забега, как сейчас, [Run](Run.md) / [RunBiomes R10](RunBiomes.md)).
- R16. **Clock out** (сдаться, «покинуть смену»): в забеге живой игрок может добровольно вернуться в лобби — пункт меню
  паузы (R17). Сначала окно подтверждения с предупреждением «Весь найденный лут будет потерян» (A / Enter — сдаться,
  B / правая кнопка — назад в меню). Сдавшийся считается погибшим (R12–R14): в одиночной игре сразу поражение и лобби,
  в сетевой он наблюдает, пока живы другие.
- R17. **Меню паузы**: Esc (в редакторе Shift+Esc — голый Esc останавливает PIE) / геймпад Menu открывает и закрывает
  меню: Resume, Key bindings (экран клавиш, как F1), Clock out (только в забеге, пока жив), Quit (выход из игры). Вверх /
  вниз — выбор, A / Enter — выбрать, B / правая кнопка — назад; мышь: наведение выбирает, щелчок выбирает пункт. Игра
  не останавливается (забег бывает сетевым): пока меню открыто, персонаж стоит (движение, обзор, прыжок, атаки
  игнорируются), курсор виден.

**Вне рамок (позже):** покупки и начисление мета-валюты (BENEFITS POINTS); кастомизация персонажа; диалоги NPC; найденные документы;
контракты с условиями и наградами (основной + побочные); ограниченные возрождения; экран итогов забега; финальный
облик лобби; выпадение предметов погибшего; мета-цель «Разорвать контракт».

**Решения:**
- Сдаться можно, но с предупреждением о полной потере лута (R16); вызывается из меню паузы по Esc и называется
  Clock out (R17), F10 убран.
- Термины исхода забега — из контракта (см. «Термины»); «Разорвать контракт» не исход забега, а цель всей игры.

## План итераций
- [x] 1. Мета-прогресс: сохранение с валютой, подсистема загрузки / записи (R6) — тесты:
  `TypicalShooter.GameLoop.MetaProgress.SaveLoad`, `.DefaultsWithoutSave`
- [x] 2. Сид забега из параметров перехода; первый уровень — первый ярус (R9, R10) — тесты:
  `TypicalShooter.GameLoop.Run.SeedFromOptions`, `.FirstLevelTierOne`
- [x] 3. Смерть игрока в забеге: здоровье без восполнения, состояние «погиб» (R12) — тест:
  `TypicalShooter.GameLoop.Death.PlayerDies`
- [x] 4. Исход забега: все погибли → поражение, отъезд с последнего уровня → победа (R14, R15, логика без перехода) — тесты:
  `TypicalShooter.GameLoop.Outcome.AllDeadFails`, `.OneAliveContinues`, `.LeavingWins`
- [x] 5. Возврат в лобби через `RunEndDelay` (переход сервера с клиентами) (R14, R15) — тест:
  `TypicalShooter.GameLoop.Outcome.ReturnsAfterDelay`
- [x] 6. Наблюдение за живыми (R13) — тест: `TypicalShooter.GameLoop.Death.SpectatesAlive`
- [x] 7. Экран конца забега «Условия контракта продлены» / «Условия контракта изменены» (R14, R15) — тест: `TypicalShooter.GameLoop.UI.RunEndScreen`
- [x] 7а. Покинуть смену: действие ввода, окно подтверждения с предупреждением, сдавшийся = погибший (R16) — тесты:
  `TypicalShooter.GameLoop.Surrender.ConfirmCountsAsDeath`, `.CancelKeepsPlaying`
- [x] 8. Режим лобби: без атак, инвентаря и волн (R2) — тест: `TypicalShooter.GameLoop.Lobby.Rules`
- [x] 9. Станции лобби: виды, действия в списке целей, имена (R3) — тест: `TypicalShooter.GameLoop.Lobby.StationLabels`
- [x] 10. Экран станции: заглушка «Скоро», магазин с валютой, доска с основным контрактом (R4, R5, R7) — тесты:
  `TypicalShooter.GameLoop.UI.StationScreen`, `.ShopShowsCurrency`, `.ContractsBoard`
- [x] 11. Лифт старта забега: ждёт всех игроков, переход с новым сидом (R8) — тест:
  `TypicalShooter.GameLoop.Lobby.RunLiftWaitsForAll`
- [x] 12. Контент: `Lvl_Lobby` коммандлетом, карта по умолчанию (R1) — PIE `TypicalShooter.GameLoop.Flow`
  (лобби → станция → лифт → `Lvl_Rooms` → смерть → лобби), скриншот `GameLoopFlow_Lobby.png`
- [x] 13. Документация: статус, CLAUDE.md, сетевая проверка цикла (listen server + клиент)
- [x] 14. Тексты по ответам: поражение «CONTRACT TERMS EXTENDED», мета-валюта «BENEFITS POINTS» — тесты:
  `TypicalShooter.GameLoop.UI.RunEndScreen`, `.ShopShowsCurrency`
- [x] 15. Меню паузы с Clock out вместо F10 (R16, R17) — тесты: `TypicalShooter.GameLoop.PauseMenu.Items`,
  `.Selection`, `.Actions`, `TypicalShooter.GameLoop.Surrender.*` (через меню), PIE `GameLoop.Flow` / `.NetFlow`
- [x] 16. Экран станции и меню паузы держат игрока как инвентарь (R4, R17) — тесты:
  `TypicalShooter.GameLoop.UI.StationScreen`, `.Surrender.ConfirmCountsAsDeath` / `.CancelKeepsPlaying`, PIE `GameLoop.Flow`
- [x] 17. Лобби: без модели оружия и рук от первого лица, без боевого HUD (R2) — тесты:
  `TypicalShooter.GameLoop.Lobby.Rules`, PIE `GameLoop.Flow`

## Как устроено
- **Мета-прогресс** (`Meta/`): `UMetaProgressSaveGame` (мета-валюта, сюжетные события, открытые области инвентаря, уровни слотов) в слоте `MetaProgress` (пользователь 0, локально у
  каждого игрока). `UMetaProgressSubsystem` (подсистема экземпляра игры) загружает слот при запуске; `AddMetaCurrency`
  (не ниже 0) сразу сохраняет и шлёт `GetChangedDelegate()`; `AddStoryEvent` так же записывает сюжетное событие
  ([ChapterEnding](ChapterEnding.md) R4; теги — `Config/DefaultGameplayTags.ini`), повтор ничего не меняет;
  `AddInventoryArea` / `ClearInventoryAreas` — области инвентаря ([ItemUpgrades](ItemUpgrades.md) R27), `SetSlotLevel` / `ClearSlotLevels` — уровни слотов (R46); `Get(WorldContext)` — подсистема текущей игры.
- **Старт забега** (`GameLoop/RunTravel.h`; имя параметра и вид URL — `RunSeedOption` / `RunURLFormat` в Project Settings → Game → Game Loop): сид едет в URL перехода (`Lvl_Rooms?RunSeed=N`, `MakeRunURL` / `ParseRunSeed`).
  `ALevelRoomsBuilder::GetStartRunSeed`: свой `Seed`, иначе `RunSeed` из `OptionsString` режима игры, иначе случайный.
  Биом первого уровня — `RunLevels::PickFirstBiome(первая запись забега, сид)`.
- **Смерть** (`GameLoop/PlayerLifeComponent`, у `ATypicalShooterCharacter`): пока не смертен, здоровье восполняется как
  раньше (`UHealthComponent::bRefillWhenDepleted`); `SetMortal(true)` (сервер) выключает восполнение, и опустевшее
  здоровье вызывает `Die()`: реплицируемый `bDead`, рэгдолл (если есть `UDeathRagdollComponent`), на каждой машине —
  `DisableMovement`, отмена способностей, у своего игрока выключен ввод пешки; `GetDiedDelegate()`.
  Предмет в слоте перерождения спасает от смертельного удара: греет свой слот или съедает душу ([ItemUpgrades](ItemUpgrades.md) R25, R25a).
- **Исход забега** (`GameLoop/RunSession`, подсистема мира, сервер): `ALevelRoomsBuilder` с `Run` в `BeginPlay` зовёт
  `BeginRun` — все компоненты жизни (уже начавшие игру и новые, `RegisterLife`) становятся смертными. Все погибли →
  `ERunOutcome::Lost`; `CompleteRun` (отъезд с последнего уровня) → `WinRun` → `Won`. Исход решается один раз,
  `GetOutcomeDelegate()`. Cvar `TypicalShooter.GameLoop.PlayersMortal 0` оставляет игроков бессмертными: PIE-тесты с
  боями на `Lvl_Rooms` не про конец забега берут `Tests/PlayerMortalityTestGuard.h`.
- **Возврат в лобби**: `UGameLoopSettings` (Project Settings → Game → Game Loop: `LobbyMap`, `RunEndDelay` = 5 с). С
  заданным лобби исход через `RunEndDelay` зовёт `UWorld::ServerTravel` в лобби (клиенты переходят вместе с сервером), а
  `CompleteRun` не начинает новый забег на месте; без лобби — как раньше (новый забег, `BeginRun` снова).
- **Наблюдение** (`GameLoop/RunSpectatorComponent` у `ATypicalShooterPlayerController`): после каждой смерти сессия
  (`UpdateSpectators`) даёт погибшим цель обзора — живого игрока (`SpectatorTargets::Next` по `GetAlivePlayers`, порядок
  подключения); если смотрел на погибшего — следующего живого. Колесо / D-pad вверх-вниз (`IA_InteractionSelect`) у
  погибшего переключают живых (`RequestStep` → `ServerStep`). Цель обзора ставит сервер (`SetViewTarget`), клиенту она
  реплицируется.
- **Экран конца забега** (`UI/Slate/RunEndScreen`, `GameLoop/RunOutcomeNoticeComponent` у контроллера): сессия при
  исходе зовёт `NotifyOutcome` у каждого контроллера → client RPC → своя машина кладёт `SRunEndScreen` поверх вьюпорта
  (ZOrder 50; затемнение, заголовок «CONTRACT TERMS AMENDED» / «CONTRACT TERMS EXTENDED», строка о возврате в лобби).
  Тексты на экране английские: пиксельный шрифт VT323 без кириллицы.
- **Меню паузы** (`GameLoop/PauseMenu` — чистое состояние `FPauseMenuState`: пункты, выбор, страница подтверждения; пункт
  `ENEMY BARS` — выключатель полос над врагами, [PushAndStun](PushAndStun.md) R20d;
  `GameLoop/PauseMenuComponent` у контроллера; `UI/Slate/PauseMenuPanel` — `SPauseMenu`): `IA_PauseMenu` (Esc / Menu,
  контекст `IMC_Gamepad`) переключает меню на своей машине (ZOrder 40). Пока оно открыто, добавлен `IMC_Dialog`
  (приоритет 2, поглощает): `IA_DialogNavigate` (D-pad / стрелки / W S вверх-вниз), `IA_DialogConfirm` (A / Enter),
  `IA_DialogCancel` (B / правая кнопка); контроллер игнорирует движение и обзор (`SetIgnoreMoveInput` /
  `SetIgnoreLookInput`, прыжок проверяет `IsMoveInputIgnored`), `IsGameInputBlocked` (атаки), режим ввода игра + UI с
  курсором. Открытие закрывает экран станции; пока меню открыто, Tab и E ничего не делают. Key bindings закрывает меню и
  открывает экран клавиш, Quit — `UKismetSystemLibrary::QuitGame` (в редакторе завершает PIE; тестам — `SetQuitOverride`).
- **Clock out** (`GameLoop/SurrenderComponent` у контроллера): пункт меню есть, если своя пешка жива и смертна
  (`CanSurrender`, `UPlayerLifeComponent::bMortal` реплицируется); подтверждение «CLOCK OUT? / ALL LOOT FOUND WILL BE
  LOST» → `ClockOut` → `ServerSurrender` → `Die()` (как смерть: наблюдение, поражение, если погибли все). Ассеты ввода
  (`IA_PauseMenu`, `IMC_Dialog`) правятся в редакторе.
- **Правила лобби** (`GameLoop/GameLoopRules`): лобби = мир карты `UGameLoopSettings::LobbyMap` (без PIE-префикса), так что
  сервер и клиенты решают одинаково, отдельный режим игры не нужен. В лобби персонаж получает прыжок и бег, но не
  стартовые предметы (`GrantStartingLoadout`: значит, и атак нет), инвентарь не открывается (`OpenInventory`), спавнеры
  волн не запускаются. `ShowsHeldWeapon`: `UCharacterActionAnimComponent` не прикрепляет модель оружия набора анимаций;
  `ShowsFirstPersonArms`: персонаж прячет руки от первого лица (`BeginPlay`); `ShowsCombatHud`: каждый `UPawnHudWidget`
  (счётчики, прицел) свёрнут, как при открытом экране. Список целей взаимодействия в лобби есть.
- **Станции** (`GameLoop/LobbyStation`, `ALobbyStation`, блюпринт `BP_LobbyStation`): серый куб со сферой взаимодействия (канал PlayerInteraction);
  меш, размер и радиус — в блюпринте.
  `Kind` (`ELobbyStationKind`: MetaShop / Wardrobe / Npc / Archive / Contracts) задаёт действие строки списка
  (`EInteractionType` Trade / Customize / Talk / Read / Review — дописаны в конец перечисления) и имя по умолчанию
  (Meta shop / Wardrobe / Colleague / Archive / Contracts — `StationNames` в настройках Game Loop); `DisplayName` его заменяет.
- **Экран станции** (`GameLoop/LobbyStationScreenComponent` у контроллера, `UI/Slate/StationScreen`): E / X на станции
  (`PrimaryInteract`) открывает на своей машине рамку с именем станции и строками `StationScreenTexts::Lines`: магазин —
  «BENEFITS POINTS: N» (мета-валюта из `UMetaProgressSubsystem`) и «NOTHING TO BUY YET», доска — основной контракт «MAIN: COMPLETE
  A RUN AND GET THE CONTRACT TERMS AMENDED», остальные — «COMING SOON». Пока экран открыт, добавлен `IMC_Dialog`:
  `IA_DialogCancel` (B / правая кнопка) закрывает, E / X тоже; компонент тикает, пока открыт, и закрывает экран, когда
  пешка дальше `ALobbyStation::GetReach()` (сфера + `ReachTolerance`). Пока экран (или меню паузы) открыт,
  `ModalScreenInput::Set` держит персонажа (игнор движения и обзора, `IMC_Dialog`) и зовёт
  `ATypicalShooterPlayerController::RefreshScreens`: курсор, `IsScreenOpen` → `GetScreenOpenChangedDelegate` — все
  `UPawnHudWidget` (боевой HUD, прицел) свёрнуты, `UInteractionListWidget` пуст, контура цели нет; атаки игнорируются.
- **Лифт старта забега** (`GameLoop/LobbyRunLift`, `ALobbyRunLift`, блюпринт `BP_LobbyRunLift`): коробка кабины (4 × 4 × 3 м, без коллизии) над
  серой плитой. Сервер каждый тик проверяет, что у каждого контроллера игрока есть пешка и она внутри кабины; тогда через
  `DepartDelay` (2 с; кто-то вышел — отсчёт сброшен) один раз `ServerTravel` на `UGameLoopSettings::RunMap` с новым
  случайным сидом (`RunTravel::MakeRunURL`). Без `RunMap` лифт пишет предупреждение и стоит.
- Компоненты контроллера: `URunSpectatorComponent` (мёртвые смотрят за живыми), `URunOutcomeNoticeComponent`
  (`SRunEndScreen`), `UPauseMenuComponent`, `ULobbyStationScreenComponent` (`SStationScreen`), `USurrenderComponent`.
- Лобби определяет `GameLoopRules::IsLobby` (мир — `LobbyMap`).

## Настройка контента
- `/Game/Levels/Maps/Common/Common/Common/Lvl_Lobby` наполняется руками (создан один раз удалённым коммандлетом:
  окружение, серая плита 30 × 30 м, пять станций дугой в 8 м перед точкой старта, лифт забега позади); в `DefaultGame.ini`
  `LobbyMap` = `Lvl_Lobby`, `RunMap` = `/Game/Levels/Maps/Common/Common/Common/Lvl_Rooms`.
- `GameDefaultMap` = `Lvl_Lobby` поставлен в `DefaultEngine.ini` руками (запись секции из кода переписывает её целиком);
  карта при запуске редактора осталась `Lvl_FirstPerson`.
- Тексты станций, паузы и экрана конца забега — Project Settings → Game → Game Loop.
- Тесты забега без лобби (новый забег на месте) очищают `LobbyMap` на время теста: `Tests/GameLoopNoLobbyScope.h`.

## Тесты
- `TypicalShooter.GameLoop.MetaProgress.*` — сохранение и загрузка мета-валюты, событий, областей инвентаря, уровней слотов (тестовый слот, удаляется после теста).
- `TypicalShooter.GameLoop.Run.SeedFromOptions` (разбор сида), `.FirstLevelTierOne` (`DA_Run_Default`: 400 сидов дают
  ровно 4 биома первого яруса).
- `TypicalShooter.GameLoop.Death.*` — смертный игрок погибает без восполнения, бессмертный восполняется, компонент есть у
  персонажа.
- `TypicalShooter.GameLoop.Outcome.AllDeadFails` / `.OneAliveContinues` / `.LeavingWins` — исход по смертям и отъезду.
- `TypicalShooter.GameLoop.Outcome.ReturnsAfterDelay` / `.StaysWithoutLobby` — переход в лобби через задержку, один раз
  (переход подменён: `URunSession::SetTravelOverride`).
- `TypicalShooter.GameLoop.Death.SpectatorTargets` (перебор по кругу), `.SpectatesAlive` (три игрока: погибший смотрит
  на живого, шаг, смерть того, на кого смотрят).
- `TypicalShooter.GameLoop.UI.RunEndScreen` (тексты), `.RunEndNotice` (контроллер узнаёт исход).
- `TypicalShooter.GameLoop.PauseMenu.Items` / `.Selection` / `.Actions` — пункты (с Clock out и без), выбор, действия.
- `TypicalShooter.GameLoop.Surrender.ConfirmCountsAsDeath` / `.CancelKeepsPlaying` / `.OnlyInRun` / `.QuitLeavesGame` —
  через компонент меню.
- `TypicalShooter.GameLoop.Lobby.Rules` — что разрешено в лобби и вне его.
- `TypicalShooter.GameLoop.Lobby.StationLabels` — строки списка целей у станций каждого вида и с заданным именем.
- `TypicalShooter.GameLoop.UI.StationScreen` (тексты-заглушки, открытие / закрытие по радиусу), `.ShopShowsCurrency`,
  `.ContractsBoard`.
- `TypicalShooter.GameLoop.Lobby.RunLiftWaitsForAll` (двое игроков: ждёт обоих, выход отменяет, переход один раз с сидом),
  `.RunLiftNeedsRunMap`.
- `TypicalShooter.GameLoop.Flow` (PIE, `Lvl_Lobby`): без стартовых предметов, Tab не открывает инвентарь, E у доски —
  основной контракт, правая кнопка закрывает, лифт → `Lvl_Rooms?RunSeed=N` (первый уровень, стартовые предметы),
  Menu → меню паузы, вниз до Clock out, Enter, Enter → поражение и экран конца → лобби через `RunEndDelay` (голый Esc в
  PIE — Stop редактора, поэтому тест жмёт Menu геймпада). В рендерящем редакторе — `GameLoopFlow_Lobby.png`,
  `_Station.png`, `_Menu.png`, `_RunEnd.png`.
- `TypicalShooter.GameLoop.NetFlow` (PIE, listen server + клиент): оба в лобби, лифт ждёт обоих и везёт обоих в забег,
  клиент покидает смену (запрос идёт на сервер) и наблюдает за хостом, хост тоже — у клиента экран поражения, оба снова
  в лобби. Настройки игры в редакторе восстанавливаются.

## Ограничения и грабли
- У рук от первого лица нет позы без оружия (`ABP_FP_Arms` держит винтовку): без модели оружия рука висела в воздухе,
  поэтому в лобби руки от первого лица скрыты целиком. Позу пустых рук — вместе с кастомизацией / анимациями.

## Открытые задачи
- [ ] Покупки за мета-валюту и её начисление за забег.
- [ ] Кастомизация, NPC, документы, контракты — содержимое станций.
- [ ] Ограниченные возрождения.
- [ ] Мета-цель «Разорвать контракт».
- [ ] Геймдизайн цикла рогалика: пока не начат.
- [ ] Экран итогов забега с цифрами (сейчас `SRunEndScreen` показывает только исход).

---
_Сверено с кодом: 2026-12-30_
