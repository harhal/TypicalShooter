# Чистка контента

Контент и код, которые игра больше не использует. Перед удалением — проверить ссылки (Reference Viewer / поиск пути
пакета в `Content/`; надёжнее — граф ссылок по всем пакетам от карт `Lvl_Lobby`, `Lvl_Rooms`, `Lvl_FirstPerson`,
`Lvl_TileWorkshop` и путей `/Game/...` в C++ / `Config`, а после удаления — `-run=CompileAllBlueprints` без
`Failed to load`).

## Удалено 2026-12-21 (всё, что не относится к забегу)

- Шаблонные варианты: `Content/Variant_Shooter` (с `Lvl_Shooter`), `Content/Variant_Horror` (с `Lvl_Horror`), их
  `__ExternalActors__` / `__ExternalObjects__` и C++ `Source/TypicalShooter/Variant_Shooter/`, `Variant_Horror/`
  (+ пути в `TypicalShooter.Build.cs`).
- Шаблонное оружие: `Content/Weapons/GrenadeLauncher`, `Weapons/Pistol`, из `Weapons/Rifle` — `SM_Rifle`, `M_Weapon`.
- `LevelPrototyping/Interactable` (JumpPad, Door, WobbleTarget), меши `SM_ChamferCube`, `SM_Plane`,
  `SM_QuarterCylinderOuter`; `Input/Touch`.
- Старый экран инвентаря: `Inventory/UI/BP_InventoryGrid`, `BP_ContainerGrid`, `BP_ItemInfo`, `BP_Slot_InventoryGrid`,
  `Inventory/Materials/M_UI_InventoryCell`, `M_UI_InventoryGrid`; шрифт Handjet (`UI/Fonts/F_Handjet`, `FF_Handjet_*`,
  `SourceArt/Fonts/Handjet`).
- 77 неиспользуемых анимаций `Characters/Mannequins/Anims`, `CR_Mannequin_FootIK` / `CR_Mannequin_Procedural`,
  `T_Manny_02_N`.
- Трущобы ([SlumsBiome](Features/SlumsBiome.md)): генератор `Private/LevelGen/Slums/` (`-SlumsOnly`), тесты
  `LevelTiles.SlumsSetValid` / `SlumsThemeValid` / `SlumsCores` / `SlumsWorkshopFlow`, `Lvl_SlumsWorkshop`, набор, тема,
  ядра и тайлы `/Game/LevelGen/Slums` и неиспользуемая часть `PA_UrbanCity`.
  **Оставлено:** 10 префабов `BP_Slums_*` (с 2026-12-21 — `/Game/Levels/Prefabs/Common/Common/Common`) — родители префабов стиля коридора биома забега
  `RoomStyles/Corridors/Slums`, — и 49 ассетов `PA_UrbanCity`, на которые они ссылаются. Генератора у них больше нет:
  правятся вручную.

Оставлены сознательно: `Lvl_FirstPerson` (стартовая карта редактора; PIE-тесты играют на её копии `Lvl_TestSandbox`),
`Lvl_TileWorkshop` (мастерская тайлов), анимации `kobo_shiba_inu_rig_*` (их пути собирает `EnemyCyberDog.cpp`).

## Удалено раньше

- 2026-11-26 (фича [врагов](Features/Enemies.md)): шаблонные NPC вместе с C++-классами `Variant_Shooter/AI` —
  `BP_ShooterNPC`, `BP_ShooterAIController`, `BP_ShooterNPCSpawner`, `ST_Shooter`, `ST_Shooter_ShootAtTarget`,
  `EQS_FindRoamLocation`, `EQS_FindSnipingLocation`.
