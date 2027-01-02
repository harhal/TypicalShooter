# Шаблоны проектирования

Правила ведения — в [README.md](README.md). Каталог показывает, что в проекте уже принято: сначала брать отсюда, новый
шаблон — когда эти не подходят.

## Выбор на этапе планирования
Выбор шаблона — часть планирования фичи: обсуждается с пользователем вместе с требованиями, до кода.
1. Назвать, что в фиче будет меняться и расти (новые типы, источники данных, экраны) и что должно проверяться без мира.
2. Предложить 1–3 варианта: шаблон, что он даёт, чего стоит, как ложится на Unreal и на каталог ниже. Дать рекомендацию.
   «Шаблон не нужен, хватит функции» — полноценный вариант: шаблон решает названную проблему, а не украшает код.
3. Записать решение в раздел «Шаблоны проектирования» документа фичи: выбранное, почему, что отвергнуто.
4. Если в ходе работы шаблон не подошёл — вернуться к обсуждению, а не менять молча.

## Каталог

| Шаблон | Где в проекте | Когда брать | Статья |
|--------|---------------|-------------|--------|
| Чистое ядро, тонкая оболочка | `ItemBuildSolver`, `LevelRooms::Generate`, `EnemyRoles` считают; компоненты и акторы применяют | любые правила и расчёты: тест без мира | [Functional Core, Imperative Shell](https://www.destroyallsoftware.com/screencasts/catalog/functional-core-imperative-shell) |
| Компонент | `UInventoryComponent`, `UItemBuildComponent`, `UHealthComponent`, `ULevelStateComponent` | поведение нужно разным акторам | [Component](https://gameprogrammingpatterns.com/component.html) |
| Наблюдатель | делегаты: `GetLayoutChangedDelegate`, `GetBuildsChangedDelegate`, `GetDepletedDelegate` | реакция на изменение без опроса в тике | [Observer](https://gameprogrammingpatterns.com/observer.html) |
| MVP | инвентарь и боевой HUD: интерфейс `*_Model` → `*_Presenter` → Slate | любой новый UI с данными игры | [Passive View](https://martinfowler.com/eaaDev/PassiveScreen.html), [Supervising Controller](https://martinfowler.com/eaaDev/SupervisingPresenter.html) |
| Правила как данные | вклады, условия и правила базы в `FItemBuild_ItemFragment`, их же даёт `ULootModifier` | эффекты складывают в ассете, а считает одно ядро для игры, стенда и лаборатории | своё |
| Объект-тип | `ULootModifier`, `ALevelTileActor` (данные — defaults класса), `ULevelBiome`, `UItemDefinition` | новые виды добавляет дизайнер, а не программист | [Type Object](https://gameprogrammingpatterns.com/type-object.html) |
| Стратегия | `TInstancedStruct`: `FExplosionBehavior`, `FCurseBehavior`, `FItemBehavior` | сменное поведение выбирается в ассете | [Strategy](https://refactoring.guru/design-patterns/strategy) |
| Подкласс-песочница | `UEnemyAbility` и абилки типов: `CanReach`, `OnStarted`, `OnEnded`, `TickUse`; `UItemAbility` — абилки предметов | у видов разное поведение на общих операциях | [Subclass Sandbox](https://gameprogrammingpatterns.com/subclass-sandbox.html) |
| Посредник | `UEnemyDirectorSubsystem` и `FEnemyGroupCoordinator` | группа согласует действия, не зная друг о друге | [Mediator](https://refactoring.guru/design-patterns/mediator) |
| Состояние | `ST_Enemy_*` (StateTree), выводимое состояние `ULevelStateComponent` | поведение явно делится на режимы | [State](https://gameprogrammingpatterns.com/state.html) |
| Умное место (Smart Object) | место в отсеке станции: `FBayClaim` ищет ближайшее, занимает, освобождает; принять ли груз, решает `ICargoReceiver` | несколько AI делят места, и место само знает, кому подходит | своё, плагин SmartObjects |
| Пакет изменений (RAII) | `UInventoryComponent::FScopedLayoutBatch` | несколько правок = одно событие | своё |

Способности, атрибуты и эффекты строятся на GAS: [GASDocumentation](https://github.com/tranek/GASDocumentation).

---
_Сверено с кодом: 2027-01-02_
