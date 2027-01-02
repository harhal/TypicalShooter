# Мануал по инструментам

Правила ведения — в [README.md](README.md). Команды — PowerShell из корня проекта. Для сокращения:

```powershell
$UE = "C:\Program Files\Epic Games\UE_5.8\Engine"; $Project = "$PWD\TypicalShooter.uproject"
```

## Окна редактора

| Инструмент | Как открыть | Что делает | Подробнее |
|------------|-------------|------------|-----------|
| Лаборатория баланса | Tools → Typical Shooter → Balance Lab или консоль `TypicalShooter.BalanceLab` | прогноз боя для сетапа, кривые, таблица убийств, CSV в `Saved/BalanceLab` | [BalanceLab.md](../Features/BalanceLab.md) |
| Окно блюпринта тайла | двойной клик по блюпринту `ALevelTileActor` | клетка, габарит роли, проблемы, у ядер — роли клеток | [TileActor.md](../Features/TileActor.md) |
| Редактор набора / темы | двойной клик по ассету | превью, список ошибок | [LevelTiles.md](../Features/LevelTiles.md), [CoreEditor.md](../Features/CoreEditor.md) |
| Редактор предмета | двойной клик по ассету `UItemDefinition` | гекс с выходами (клик по грани), данные, ошибки, стенд: итог сборки и источники чисел | [ItemUpgrades.md](../Features/ItemUpgrades.md) |
| Новый предмет | Content Browser → Add → Items → Item | создаёт предмет по заготовке из настроек Item Editor | [ItemUpgrades.md](../Features/ItemUpgrades.md) |
| Мастерская тайлов | карта `Lvl_TileWorkshop` | тайлы и темы рядом | [LevelTiles.md](../Features/LevelTiles.md) |

## Консольные команды

| Команда | Действие |
|---------|----------|
| `TypicalShooter.Enemies.Waves 0` | волны врагов не начинаются |
| `TypicalShooter.Enemies.Debug.Coordination 1` | рисует роли, жетоны, точки, секторы |
| `TypicalShooter.GameLoop.PlayersMortal 0` | игроки бессмертны в забеге |
| `TypicalShooter.Inventory.CloseAreas` | закрывает открытые области инвентаря: в сохранении и в текущем забеге (не в Shipping) |
| `TypicalShooter.Inventory.UpgradeSlot 0` | поднимает базовое питание слота на уровень, в сохранении и в забеге; 0–2 — оружие (центр, левый, правый), 3 — щит, 4 — перерождение, 5 — прыжок, 6 — додж (не в Shipping) |
| `TypicalShooter.Inventory.ResetSlots` | сбрасывает уровни слотов, там же (не в Shipping) |
| `TypicalShooter.BalanceLab` | открывает лабораторию баланса (редактор) |

## Настройки проекта
Project Settings → Game, хранятся в `Config/DefaultGame.ini` (все поля, это проверяет тест): Balance Lab, Balance Lab Look, Character Stats, Combat HUD, Difficulty Level, Editor Look, Enemy Coordination, Enemy Level,
Enemy Look, Enemy Weak Spots, Game Items, Game Loop,
Game Input, HUD Style, Interaction, Inventory UI, Item Build, Item Cells, Item Editor, Item Info, Level Generation, Level States, Level Theme, Level Tile Editor, Level Tile Preview, Loot, Materialization, Meta Progress, NeoPlasma, Push and Stun, Service Robots, Shooting, Shop, State Indicators, Story, Weapon Smoke.

Сеть: `NetClientTicksPerSecond=1000` в `Config/DefaultEngine.ini` — сервер обслуживает всех клиентов каждый кадр. С движковыми 200 неподвижный
объект мог не дойти до вошедшего позже; ловит `NeoPlasma.Container.Replicates`.

## Очередь за Unreal
`Tools/UnrealQueue/uq.ps1` — общая очередь этого компьютера: через неё сессии Claude запускают сборки, тесты и редактор. Рабочая
копия лежит вне папок проекта, в `%LOCALAPPDATA%\UnrealQueue\uq.ps1`, чтобы ею пользовались и старые ветки; после правки скрипта её
надо скопировать туда заново. Проверка самого скрипта, без Unreal: `Tools/UnrealQueue/uq.tests.ps1`.
```powershell
$uq = "$env:LOCALAPPDATA\UnrealQueue\uq.ps1"        # из Git Bash: powershell -NoProfile -ExecutionPolicy Bypass -File "$LOCALAPPDATA/UnrealQueue/uq.ps1" ...
& $uq status                                        # кто держит Unreal и кто следующий
& $uq build  <папка> name=<поток>
& $uq test   <папка> name=<поток> filter=TypicalShooter.Push.   # без filter — оба полных набора
& $uq editor <папка> name=<поток> minutes=20        # вернётся, когда редактор и MCP готовы; закончить: done <id> name=<поток>
& $uq editor <папка> name=<поток> livecoding=yes    # с Live Coding: только если нужна горячая компиляция внутри редактора
& $uq run    <папка> name=<поток> command="..."     # коммандлет или скрипт, который сам запускает Unreal
& $uq wait   <id>                                   # продолжить после кода 75, место в очереди то же
```
- Вызывать на переднем плане с пределом вызова **10 минут**: фоновых процессов нет, работа живёт внутри вызова и умирает вместе с
  ним. Коды: 0 — успех, 1 — неудача, 75 — очередь не дошла или в вызове осталось мало времени: сразу повторить `wait <id>`.
- Место в очереди держится 45 секунд между вызовами, потом пропускает других вперёд, а через 5 минут молчания пропадает. Место
  упавшей или прерванной работы свободно сразу. Без очереди дольше часа работа сдаётся и называет, кто её держал.
- Работа дольше вызова или с молчащим логом останавливается. Прерванная сборка при повторе продолжает с места; тесты дольше
  9 минут делить через `filter`.
- Вместе не идут: две сборки (общий мьютекс UnrealBuildTool), два редактора (порт MCP), любые две работы в одной папке. Тесты
  разных папок идут рядом со сборкой и по двое, если хватает памяти.
- Редактор из очереди открывается с `-LiveCoding=0` и не мешает сборкам других папок; очередь добавляет сборке `-NoHotReload`,
  чтобы UnrealBuildTool, увидев запущенный редактор, не писал модули с суффиксом. Сборка всё же ждёт любой редактор, если он
  открыт с `livecoding=yes` (мьютекс Live Coding общий на движок) или мимо очереди, и если её команда своя (`run kind=build`)
  и без `-NoHotReload`. В редакторе без Live Coding не вызывать `CompileLiveCoding`: он включил бы его и остановил чужие сборки.
- Редактор — единственное, что остаётся после вызова. Когда прошли его `minutes` и место кому-то нужно, очередь просит его
  закрыться, как крестиком окна: с несохранённым он останется открыт. Продлить: `extend <id> name=<поток> minutes=10`.
- Общий кэш `zenserver`, запущенный первой работой, закрывается вместе с ней: соседний прогон или редактор может ненадолго остаться
  без кэша.
- Запущенное мимо очереди, в том числе редактор пользователя, скрипт видит, ждёт и никогда не закрывает.
- Пока работа стоит в очереди или идёт, файлы её папки не менять: она возьмёт то, что лежит там в момент запуска.

## Командная строка
Сессии Claude запускают это через очередь выше.

Сборка (редактор закрыт):
```powershell
& "$UE\Build\BatchFiles\Build.bat" TypicalShooterEditor Win64 Development -Project="$Project" -WaitMutex
```
Все тесты; результат — строки `Test Completed. Result=` в логе (правила — [Testing.md](../Testing.md)):
```powershell
& "$UE\Binaries\Win64\UnrealEditor-Cmd.exe" $Project "-ExecCmds=Automation RunTests TypicalShooter.+HarhalHexagonalGrid.;Quit" -unattended -nopause -NullRHI "-abslog=$PWD\Saved\Logs\Tests.log"
```
Проверка тайлов, наборов, стилей, тем и профилей (код выхода 1 при ошибках):
```powershell
& "$UE\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -run=ValidateLevelTiles -unattended -nopause
```
Компиляция всех блюпринтов:
```powershell
& "$UE\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -run=CompileAllBlueprints -unattended -nopause -NullRHI -stdout
```

## Unreal MCP
Управление открытым редактором из Claude Code: сервер `http://127.0.0.1:8000/mcp`, запускается вместе с редактором. Приёмы и
грабли — раздел «Editing assets through Unreal MCP» в [CLAUDE.md](../../CLAUDE.md).

Чтение графа (`read_graph_dsl`) меняет блюпринт: редактор считает его несохранённым, а у каждого узла «Assign On...» появляется лишнее событие `<Событие>_Event_0`, ни с чем не соединённое. После одного только чтения блюпринт
не сохраняют («Don't Save»), а перед сохранением правки такие события удаляют. За врагами следит `TypicalShooter.Enemies.Blueprints.*`.

## Купленные паки
В git попадает только используемая часть пака:
1. `python -I SourceArt/PackSubset/pack_closure.py ThirdParty/<Pack>` — список нужных файлов в `Saved/PackClosure.txt`.
2. `SourceArt/PackSubset/shrink_textures.py` — уменьшает их текстуры до 1024 px; команда запуска — в начале скрипта.
3. `git add --pathspec-from-file=Saved/PackClosure.txt`.

---
_Сверено с кодом: 2027-01-01_
