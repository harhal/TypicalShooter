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
Game Input, HUD Style, Interaction, Inventory UI, Item Build, Item Cells, Item Editor, Item Info, Level Generation, Level States, Level Theme, Level Tile Editor, Level Tile Preview, Loot, Meta Progress, NeoPlasma, Push and Stun, Shooting, Shop, State Indicators, Story, Weapon Smoke.

Сеть: `NetClientTicksPerSecond=1000` в `Config/DefaultEngine.ini` — сервер обслуживает всех клиентов каждый кадр. С движковыми 200 неподвижный
объект мог не дойти до вошедшего позже; ловит `NeoPlasma.Container.Replicates`.

## Командная строка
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

## Купленные паки
В git попадает только используемая часть пака:
1. `python -I SourceArt/PackSubset/pack_closure.py ThirdParty/<Pack>` — список нужных файлов в `Saved/PackClosure.txt`.
2. `SourceArt/PackSubset/shrink_textures.py` — уменьшает их текстуры до 1024 px; команда запуска — в начале скрипта.
3. `git add --pathspec-from-file=Saved/PackClosure.txt`.

---
_Сверено с кодом: 2026-12-31_
