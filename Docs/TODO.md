# TODO

Сводный список задач по всем фичам. Источники: «Открытые задачи» документов в `Docs/Features/` и заметки по прогону
2026-12-09; сверено с кодом и документами 2026-12-16. Когда задачу берут в работу, её переносят в план итераций нужной фичи, а отсюда вычёркивают.

**Категории**
- **Баг** — уже сделанное работает не так, как задумано.
- **Доработка** — исправить или улучшить уже сделанное.
- **План** — новая функциональность.
- **Заметка** — наблюдение, проверка или вопрос, который надо решить. Чёткой задачи пока нет.

**Объём**
- **S** — одна итерация, до ~200 строк.
- **M** — 2–5 итераций.
- **L** — отдельная фича со своим документом.

Внутри категории задачи сгруппированы по объёму, а внутри объёма — по разделам фич. Пометка ★ — из прогона
2026-12-09, это приоритет.

---

## Баги

### S
- **Темп стрельбы зависит от частоты кадров** ([Shooting](Features/Shooting.md)): винтовка за 6 с непрерывного огня делает
  45 выстрелов при 60 кадрах в секунду и 51 на мелком шаге. Каждый выстрел ставит новый таймер на полный интервал
  (`UAttackGameplayAbility::SetTimer`), и ожидание ближайшего кадра теряется каждый раз. Касается и врагов: у них та же атака.
- **Зажатый огонь не возобновляется после перезарядки** ([Shooting](Features/Shooting.md)): пустой магазин завершает атаку
  (`UAttackGameplayAbility::FireNextShot`), и, пока игрок не отпустит и не нажмёт кнопку снова, оружие молчит.

---

## Доработки

### S
- **Укрытия врагов** ([EnemyTactics](Features/EnemyTactics.md)): враг, не нашедший укрытия, ищет его снова только по
  следующей причине; за укрытием ниже цели (пандус) выглядывает с токеном, но не стреляет.
- **Слоты** ([PuzzleSlots](Features/PuzzleSlots.md))
  - Маркеры слотов в превью и окне заготовки.
  - Варианты разрушаемого объекта в стилях арен: код есть, списки в контенте пустые.
- **Механизм** ([LevelRooms](Features/LevelRooms.md)): реакция на заряд батареи без перекладки.
- **Подписи заготовок** над превью в мастерской ([LevelTiles](Features/LevelTiles.md)).
- **Переименование** `ULevelArenaStyle` / `FLevelArenaStyleEntry`, отложено ([BiomeSettings](Features/BiomeSettings.md)).
- **Переназначение клавиш** ([InventoryUI](Features/InventoryUI.md)): предупреждать о занятой клавише; геймпад, оси, Tab / E.
- **Дорожки энергосети** частично перекрываются спицами соседей ([HudStyle](Features/HudStyle.md)).

### M
- **Баланс** ([Balance](Features/Balance.md)): подобрать числа в игре по предложениям P1–P5 (плейтест).
- **Киберсобака** ([EnemyTactics](Features/EnemyTactics.md)): исправить физ-ассет и вернуть рэгдолл; клипы попадания и
  появления.

### L
- **Графика** (арт-направление): заменить серые заготовки ассетами.
  - Биомы и стили арен ([Run](Features/Run.md)); трущобы собраны из пака, осталась стилизация
    ([SlumsBiome](Features/SlumsBiome.md)).
  - Скайбоксы, лампы и иконки биомов ([BiomeSettings](Features/BiomeSettings.md)).
  - Триггеры и лампочки головоломок ([ArenaPuzzles](Features/ArenaPuzzles.md)), лампы состояния и их звук
    ([StateIndicators](Features/StateIndicators.md)).
  - Снаряд ([Shooting](Features/Shooting.md)).
  - Звук и VFX врагов ([Enemies](Features/Enemies.md)), звук попадания в уязвимую зону
    ([EnemyTactics](Features/EnemyTactics.md)).

---

## Планы

### S
- **Иконки наград у выходов** ([LevelRooms](Features/LevelRooms.md)). Каркас голограммы
  есть (`FLevelParams::RewardIcon`), но награды выходам пока никто не задаёт.

### M
- **Уровни** ([LevelRooms](Features/LevelRooms.md))
  - Террасы в пределах одного слоя.
  - Люки.
  - Подсказка на стене комнаты с наградой, вид механизма.
  - Особая наградная таблица бонусного лифта.
- **Знак выхода** ([LevelGeneration](Features/LevelGeneration.md)): пиксельный шрифт, эффект голограммы.
- **Лут** ([LootGeneration](Features/LootGeneration.md))
  - Дроп с врагов через `ULootTable`.
  - Модификаторы уровня лута от персонажа ([Run](Features/Run.md)).
- **Источники энергии** ([PowerSources](Features/PowerSources.md))
  - Генераторы батарей.
  - Источники душ.
- **Стрельба** ([Shooting](Features/Shooting.md))
  - Эффект на цель или на себя при попадании.
  - Сопротивления типам урона.
- **Приёмники** ([ReceiverAbilities](Features/ReceiverAbilities.md))
  - Остальные поведения взрыва и щита.
  - Остальные проклятия.
- **UI инвентаря** ([InventoryUI](Features/InventoryUI.md)): подсказки кнопок геймпада на экране.
- **Взаимодействие** ([Interaction](Features/Interaction.md)): другие типы взаимодействия, например подбор предмета с
  земли.
- **Инвентарь** ([Inventory](Features/Inventory.md)): выбрасывание предметов в мир.

### L
- **Поведение врагов** ([EnemyTactics](Features/EnemyTactics.md))
  - Уклонение.
  - Прыжки с балконов ([LevelStructures](Features/LevelStructures.md)).
  - Перебежки под прикрытием, подавление огнём.
- **Боссы** ([EnemyCoordination](Features/EnemyCoordination.md), [LevelRooms](Features/LevelRooms.md)): настоящие боссы со
  свитой и своими правилами токенов. Сейчас босс — усиленный `BP_Enemy`.
- **Навигация дронов** ([Locomotion](Features/Locomotion.md)): летающий путь. Сейчас имп-дрон обходит препятствия локально.
- **Распределение врагов между игроками** ([EnemyCoordination](Features/EnemyCoordination.md)).
- **Движение игрока** ([Locomotion](Features/Locomotion.md)): рывок, подкат, бег по стене.
- **Забег** ([Run](Features/Run.md), [Enemies](Features/Enemies.md))
  - Смерть игрока как конец забега.
  - Сброс снаряжения.
  - Экран итогов.
  - Мета-прогресс.
- **Стрельба** ([Shooting](Features/Shooting.md))
  - Хитскан-атаки.
  - Атаки-коллайдеры (зона).
- **Ближний бой игрока** ([Locomotion](Features/Locomotion.md), [ReceiverAbilities](Features/ReceiverAbilities.md))
  - Приёмник и абилка.
  - Хитбокс удара.
  - Урон.
- **Инвентарь** ([Inventory](Features/Inventory.md), [Items](Features/Items.md))
  - Многоклеточные предметы (`Size`).
  - Стаки.
  - Фрагменты с геймплейным эффектом: использование, экипировка.
- **Эффекты соседства предметов** ([Inventory](Features/Inventory.md), [ItemPowerGrid](Features/ItemPowerGrid.md))
  - Особые эффекты, меняющие поведение абилок. Начать с геймдизайна.
- **Лист персонажа** ([ReceiverAbilities](Features/ReceiverAbilities.md)): отдельный экран.
- **Опасные зоны** ([LevelGeneration](Features/LevelGeneration.md), этап 3).
- **Геймдизайн цикла рогалика**: пока не начат.

---

## Заметки

### Сеть (M на каждую фичу)
На listen server с клиентом тестами покрыты: огонь клиента и точка вылета (`Shooting.ClientFire`, `Shooting.MuzzleFlow`),
уязвимые зоны, хитмаркер и здоровье в HUD (`Enemies.WeakSpots.Flow`), знаки типов врагов (`Enemies.Types.Flow`),
состояния дверей, механизмов, магазина, лифтов и выходов (`StateIndicators.Flow`). Не проверены:
- инвентарь и событие раскладки на клиенте;
- выбор цели взаимодействия;
- полёт снарядов на клиенте;
- заряды и перезарядка;
- липкие снаряды и увод прицела;
- движение врагов и координация с несколькими игроками;
- перестройка уровня;
- темы, свет и декор забега на клиенте;
- покупка в магазине, разрушение укрытий, поездка в лифте.

### Решить
- **Спринт по L3** не выключается сам при остановке. Нужно ли? ([Locomotion](Features/Locomotion.md))
- **Неуязвимость** во время спавн-анимации врага ([Enemies](Features/Enemies.md)).
- **Фильтр тайлов** «стена наружу / между блоками» ([LevelTiles](Features/LevelTiles.md)).
- **Арт-направление**: пикселизация, контуры, освещение, анимация врагов, вид игрока ([ArtDirection](ArtDirection.md)).

### Проверить
- Рывок при пересборке уровня во время поездки в лифте; если есть — собирать уровень по частям
  ([LevelGenerationRules](Features/LevelGenerationRules.md), 7c).
- Скриншоты серых ядер и ниши у комнаты с наградой ([LevelGenerationRules](Features/LevelGenerationRules.md)).
- Отладочную отрисовку координации глазами в PIE ([EnemyCoordination](Features/EnemyCoordination.md)).
- Источники анимаций после просмотра паков, затем обновить таблицы «Сейчас» ([Locomotion](Features/Locomotion.md)).

### Ждут другого
- Цвета редкости из превью (`Uncommon 6FD36B`, `Legendary FF8A1F`) — когда появятся такие ассеты
  ([HudStyle](Features/HudStyle.md)).
- HUD-виджеты шаблона (`UI_Shooter`, `UI_Horror`) не переведены, в игре не используются. Кандидаты в
  [ContentCleanup](ContentCleanup.md).

### Известные особенности
- Луч сквозь решётку над коридором упирается в скосы нижней клетки у срезанных углов
  ([LevelStructures](Features/LevelStructures.md)). Так и задумано.
