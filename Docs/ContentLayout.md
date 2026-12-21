# Раскладка контента

Где лежит каждый ассет в `Content/`. Живой документ: обновляется в конце каждой фичи перед PR, вместе с остальной
документацией (шаг в `.claude/skills/feature-workflow`). Фича, которая ввела раскладку, — [ContentLayout](Features/ContentLayout.md).

_Сверено с контентом: 2026-12-21_

## Правило

```
Content/<Домен>/<Тип>/<Ярус|Common>/<Биом|Common>/<Комната|Common>/<Ассет>
```

- **Домен** — крупная область игры: `Levels`, `Enemies`, `Items`, `UI`, `Characters`, `Weapons`, `Input`, `Framework`,
  `Prototyping`; купленные паки — `ThirdParty/<Пак>` со своей внутренней структурой (не по правилу).
- **Тип** — вид ассета. В `Levels` его задаёт префикс имени (`ContentLayout::GetLevelsType`), так что генераторы
  знают только место (ярус / биом / комнату) и имя; в остальных доменах — таблицы ниже.
- Ассет вне комнат и биомов лежит в `Common/Common/Common` (`ContentLayout::GetSharedFolder / GetSharedPath`); уровни
  ниже типа сохранены, чтобы ассет, который станет своим для яруса или биома (лут биома, враг яруса), просто сменил место.
- **Ярус** — `Tier1`, `Tier2`, `Tier3`, `Finale`; `Common` — общий для всех ярусов.
- **Биом** — имя биома каталога (`Slums`, `Foundry`…), `Test` — тестовый биом; `Common` — общий для яруса.
- **Комната** — стиль комнаты `<Вид>_<Стиль>` (`Arena_Market`, `Corridor_Slums`, `Shop_Pawnshop`, `RewardRoom_Stash`,
  `Elevator_StreetLift`); `Common` — не принадлежит одной комнате (биом, тема, общие заготовки).
- Фирменный стиль биома лежит под биомом (`Tier1/Slums/Arena_Market`), общий стиль яруса — под `Common`
  (`Tier1/Common/Arena_Overpass`), серые шаблоны стилей — `Common/Common/<Вид>_<Стиль>`.

Код: [ContentLayout.h](../Source/TypicalShooter/Public/Content/ContentLayout.h) (`GetLevelsPath`, `GetGreyPath`,
`GetFolder`), места стилей и биомов каталога — `BiomeContent::GetStyleScope` / `GetBiomeScope`.

## Levels

| Тип | Префиксы | Что |
|-----|----------|-----|
| `Styles` | `DA_<Вид>Style_` | ассеты стилей комнат |
| `TileSets` | `DA_TileSet_` | наборы тайлов (стилей и общий `DA_TileSet_GreyRooms`) |
| `Tiles` | `DA_Tile_`, `DA_Core_`, `DA_Structure_` | тайлы, ядра, структуры |
| `SlotObjects` | `DA_Slot_` | объекты слотов (триггеры, механизмы) |
| `Prefabs` | `BP_` | префабы тайлов, ядер, триггеров; серые `BP_GreyRoom_*`, `BP_PuzzleTrigger_*`, наследие трущоб `BP_Slums_*` |
| `Encounters` | `DA_Encounter_` | противники стилей арен |
| `Biomes` | `DA_Biome_`, `DA_Theme_` | биомы и их темы |
| `Materials` | `M_`, `MI_`, `MF_` | материал темы `M_LevelTheme`, `MI_LevelTheme_*`, поверхности биомов `MI_<Биом>_Surface` |
| `Runs` | `DA_Run_`, `DA_Layout_` | забег `DA_Run_Default`, профили раскладки |
| `Maps` | `Lvl_` | `Lvl_Lobby`, `Lvl_Rooms`, `Lvl_TileWorkshop`, `Lvl_FirstPerson` (все в `Common/Common/Common`) |

Примеры:
- `Levels/Styles/Tier1/Slums/Corridor_Slums/DA_CorridorStyle_Slums`, его тайлы `Levels/Tiles/Tier1/Slums/Corridor_Slums/DA_Tile_Slums_*`,
  префабы `Levels/Prefabs/Tier1/Slums/Corridor_Slums/BP_Slums_*`.
- `Levels/Biomes/Tier2/Foundry/Common/DA_Biome_Foundry`, `Levels/Materials/Tier2/Foundry/Common/MI_Foundry_Surface`.
- Финал: `Levels/Styles/Finale/Boardroom/Arena_Boardroom`, `…/Elevator_ExecutiveLift`.
- Серое: `Levels/Prefabs/Common/Common/Common/BP_GreyRoom_Wall`, `Levels/TileSets/Common/Common/Arena_Ritual/DA_TileSet_ArenaStyle_Ritual`.
- Тест: `Levels/Biomes/Common/Test/Common/DA_Biome_Test`, `DA_Theme_TestHalls`.

## Enemies

| Тип | Что |
|-----|-----|
| `Blueprints` | `Common/Common/Common`: `BP_Enemy`, `BP_EnemyAIController`, `BP_Enemy_<Тип>`; `Common/Test/Common/BP_Boss` (заглушка босса); `Finale/Boardroom/Common/BP_Boss_Finale` |
| `AI` | `Common/Common/Common/ST_Enemy` (генерируется `-run=BuildEnemyStateTree`) |
| `Meshes` | модель собаки `kobo_shiba_inu` (+ скелет, физика) |
| `Animations` | клипы собаки `kobo_shiba_inukobo_shiba_inu_rig_*` (их пути собирает `EnemyCyberDog.cpp`) |
| `Materials` / `Textures` | `palette321` / `palette32` (палитра собаки) |

Всё — в `Common/Common/Common`, кроме боссов (см. `Blueprints`).

## Остальные домены

Всё в `<Домен>/<Тип>/Common/Common/Common`.

| Домен | Тип | Что |
|-------|-----|-----|
| `Items` | `Blueprints` | `BP_ItemsContainer` |
| | `LootTemplates` | `DA_Loot_*` (шаблоны предметов, `-run=ApplyPowerSourcesContent` делает конвертеры) |
| | `LootModifiers` | `DA_Mod_*` |
| | `Rarities` | `DA_Rarity_*` |
| | `LootTables` | `DA_LootTable_*` |
| | `Icons` | `T_Icon_*` (`-run=ImportHudAssets`, `ItemIcons::Folder`) |
| `UI` | `Widgets` | `BP_HUD`, `BP_InteractionHint`, `BP_InteractionItem`, `BP_KeyHint` |
| | `Fonts` | `F_VT323`, `FF_VT323_Regular` |
| | `Textures` | `T_UI_Frame`, `T_UI_CellSeal` |
| | `Materials` | `M_PP_InteractionOutline` |
| `Characters` | `Blueprints` | `BP_FirstPersonCharacter` |
| | `Meshes` | манекены `SK_Mannequin`, `SKM_Manny_Simple` / `SKM_Quinn_Simple`, `PA_Mannequin` |
| | `Animations` | `ABP_*`, `AM_*`, `BS_*`, `AO_*`, клипы `MM_*` / `MF_*` |
| | `AnimSets` | `DA_AnimSet_*` |
| | `Rigs` | `CR_Mannequin_Body`, `CtrlRig_FPWarp` |
| | `Materials` / `Textures` | манекены, `MI_FirstPersonColorway` |
| `Weapons` | `Meshes` / `Materials` / `Textures` | винтовка (`SKM_Rifle`, `SK_Rifle`, `PA_Rifle`, `M_Rifle`, `T_Rifle_*`) |
| `Input` | `Actions` | `IA_*` (сгенерированные `-run=ApplyInputContent` и шаблонные) |
| | `Contexts` | `IMC_*` |
| | `Blueprints` | `BPI_TouchInterface` |
| `Framework` | `Blueprints` | `BP_FirstPersonGameMode`, `BP_FirstPersonPlayerController` |
| `Prototyping` | `Meshes` / `Materials` / `Textures` | шаблонные `SM_Cube` / `SM_Ramp`…, сетка `M_PrototypeGrid`, `MI_PrototypeGrid_*` (серые коробки) |
| `ThirdParty` | `PA_UrbanCity/<Materials|StaticMeshes|Textures>` | используемая часть пака (`SourceArt/PackSubset`) |

`Collections` и `Developers` — служебные папки редактора, вне правила.

## Как переносить

Скрипты в [SourceArt/ContentLayout](../SourceArt/ContentLayout/) (редактор закрыт):
1. План `old,new`: `plan_levels.py` (уровни, враги) / `plan_rest.py` (остальное) `> Saved/<план>.csv`.
2. Пути в коде, конфигах и доках: `python -I SourceArt/ContentLayout/rewrite_paths.py <план> Source Config Docs CLAUDE.md`,
   затем сборка — дефолты классов должны ссылаться уже на новые пути, иначе движок отменяет перенос.
3. Перенос (одной пачкой: `CONTENT_LAYOUT_BATCH=0`, по умолчанию; пачки по частям теряли ссылки): `UnrealEditor-Cmd <uproject> -run=pythonscript -script="<путь без пробелов>/move_assets.py <план>" -unattended -nopause -NullRHI`.
   Карту с внешними актёрами (OFPA) переносить загруженной (`load_map`, затем переименование), иначе переедут не все актёры.
4. Ссылки, оставшиеся на старых путях: временно добавить в `DefaultEngine.ini` `[CoreRedirects]` `+PackageRedirects=(OldName=…,NewName=…)`
   на весь план, пересохранить найденные `find_stale.py` пакеты, убрать редиректы.
5. Проверка: `find_stale.py` пуст (кроме строк шаблона в картах — см. ниже), `compare_refs.py` — ни один ассет не потерял
   ссылку (потерявшие — наборы тайлов — чинит `repair_tilesets.py` из оригинала с временными редиректами),
   `-run=CompileAllBlueprints` без `Failed to load`, все тесты.
6. Карта, пересохранённая в коммандлете, теряет построенный навмеш (PIE остаётся без навигации — враги стоят):
   `UnrealEditor-Cmd <uproject> "-ExecCmds=py <путь>/rebuild_navigation.py" -unattended -nopause -NullRHI`, `MAP` = пакет карты.

`Lvl_Lobby` / `Lvl_Rooms` / `Lvl_TileWorkshop` содержат строку `/Game/FirstPerson/Lvl_FirstPerson` — след создания из шаблона,
не ссылка.

Не запускать `-run=ResavePackages -FixupRedirects`: он удаляет и редиректоры в установке движка.
