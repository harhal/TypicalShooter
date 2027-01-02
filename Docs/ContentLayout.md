# Раскладка контента

Где лежит каждый ассет в `Content/`. Живой документ: обновляется в конце каждой фичи перед PR, вместе с остальной
документацией (шаг в `.claude/skills/feature-workflow`). Фича, которая ввела раскладку, — [ContentLayout](Features/ContentLayout.md).

_Сверено с контентом: 2027-01-01_

## Правило

```
Content/<Домен>/<Тип>/<Ярус|Common>/<Биом|Common>/<Комната|Common>/<Ассет>
```

- **Домен** — крупная область игры: `Levels`, `Enemies`, `Items`, `UI`, `Characters`, `Weapons`, `Input`, `Framework`,
  `Prototyping`, `Balance`, `Story`, `NeoPlasma`, `Blood`, `Scrap`, `Recycling`; купленные паки — `ThirdParty/<Пак>` со своей внутренней структурой (не по правилу).
- **Тип** — вид ассета. В `Levels` его задаёт префикс имени (таблица ниже), в остальных доменах — таблицы ниже.
- Ассет вне комнат и биомов лежит в `Common/Common/Common`; уровни
  ниже типа сохранены, чтобы ассет, который станет своим для яруса или биома (лут биома, враг яруса), просто сменил место.
- **Ярус** — `Tier1`, `Tier2`, `Tier3`; `Common` — общий для всех ярусов.
- **Биом** — имя биома каталога (`Slums`, `Foundry`…), `Test` — тестовый биом; `Common` — общий для яруса.
- **Комната** — стиль комнаты `<Вид>_<Стиль>` (`Arena_Market`, `Corridor_Slums`, `Shop_Pawnshop`, `RewardRoom_Stash`,
  `Elevator_StreetLift`, арена босса `BossArena_<Биом>`); `Common` — не принадлежит одной комнате (биом, тема, общие заготовки).
- Фирменный стиль биома лежит под биомом (`Tier1/Slums/Arena_Market`), общий стиль яруса — под `Common`
  (`Tier1/Common/Arena_Overpass`), серые шаблоны стилей — `Common/Common/<Вид>_<Стиль>`.

Кода и теста раскладки нет: этот документ — единственное описание, соблюдается руками.

## Levels

| Тип | Префиксы | Что |
|-----|----------|-----|
| `Styles` | `DA_<Вид>Style_` | ассеты стилей комнат |
| `TileSets` | `DA_TileSet_` | наборы тайлов (стилей и общий `DA_TileSet_GreyRooms`) |
| `SlotObjects` | `DA_Slot_` | объекты слотов (триггеры, механизмы, предложения магазинов, станции переработки `DA_Slot_<Стиль>_Station`) |
| `Prefabs` | `BP_` | тайлы (в том числе ядра, структуры, двери, прилавок магазина `BP_GreyRoom_Shop_Counter`) и префабы объектов слотов; серые `BP_GreyRoom_*`, уголки под станцию `BP_<Стиль>_ChamferStation` (кроме серого — наследники `BP_GreyRoom_ChamferStation`), `BP_PuzzleTrigger_*`, наследие трущоб `BP_Slums_*`, станция и лифт лобби `BP_LobbyStation` / `BP_LobbyRunLift`, ключ-карта `BP_KeyCard` |
| `Encounters` | `DA_Encounter_` | противники стилей арен |
| `Biomes` | `DA_Biome_`, `DA_Theme_` | биомы и их темы |
| `RewardContainers` | `DA_RewardContainers_` | какие контейнеры стоят на каких местах уровня |
| `Materials` | `M_`, `MI_`, `MF_` | материал темы `M_LevelTheme`, `MI_LevelTheme_*`, плашка ключ-карты `MI_KeyCard`, поверхности биомов `MI_<Биом>_Surface` |
| `Runs` | `DA_Run_`, `DA_Layout_` | забег `DA_Run_Default`, профили раскладки |
| `Maps` | `Lvl_` | `Lvl_Lobby`, `Lvl_Rooms`, `Lvl_TileWorkshop`, `Lvl_FirstPerson` (все в `Common/Common/Common`) |

Примеры:
- `Levels/Styles/Tier1/Slums/Corridor_Slums/DA_CorridorStyle_Slums`, его тайлы
  `Levels/Prefabs/Tier1/Slums/Corridor_Slums/BP_Slums_*`.
- `Levels/Biomes/Tier2/Foundry/Common/DA_Biome_Foundry`, `Levels/Materials/Tier2/Foundry/Common/MI_Foundry_Surface`.
- Арена босса: `Levels/Styles/Tier1/Slums/BossArena_Slums/DA_BossArenaStyle_Slums`.
- Серое: `Levels/Prefabs/Common/Common/Common/BP_GreyRoom_Wall`, `Levels/TileSets/Common/Common/Arena_Ritual/DA_TileSet_ArenaStyle_Ritual`.
- Тест: `Levels/Biomes/Common/Test/Common/DA_Biome_Test`, `DA_Theme_TestHalls`.

## Enemies

| Тип | Что |
|-----|-----|
| `Blueprints` | `Common/Common/Common`: `BP_Enemy`, `BP_EnemyAIController`, `BP_Enemy_<Тип>`, `BP_EnemyHazardZone` (метка и огонь кастера), дочерний `BP_EnemyRitualCircle` (круг призывательницы), эффекты головы Enforcer `BP_Enforcer_HeadBurst` (осколки) и `BP_ElectricArcs` (дуги), компоненты `BP_DemonBurn` (демон сгорает после смерти), `BP_MaskDistortion` (маска демона искажается на время атаки) и `BP_RobotSpillsParts` (у робота сгорает обшивка и вываливаются запчасти); `Common/Test/Common/BP_Boss` (заглушка босса); босс яруса — `<Ярус>/Common/Common/BP_Boss_<Имя>` (`BP_Boss_Centaur` его волна `BP_EnemyShockwave` и ракета `BP_BossRocket`) |
| `AI` | деревья StateTree: общая часть `ST_Enemy_Positioning` (роли, движение, укрытия) и дерево босса яруса `<Ярус>/Common/Common/ST_Boss_<Имя>`, дерево типа `ST_Enemy_<Тип>`, которое её вкладывает (кроме `ST_Enemy_Leech` и `ST_Enemy_TieParasite`; `ST_Enemy_Shooter` — у всех стрелков и боссов) |
| `Abilities` | абилки босса яруса `<Ярус>/Common/Common/GA_Boss_<Приём>` (`GA_Boss_Slam`, `GA_Boss_Ram`, `GA_Boss_Rockets`); абилки противников `GA_Enemy_<Действие>` (граф атаки и её числа): `GA_Enemy_Ritual`, `GA_Enemy_Mark`, `GA_Enemy_Link`, `GA_Enemy_Lunge`, `GA_Enemy_Grip`, `GA_Enemy_TakeOff`, `GA_Enemy_Dash`; без графа, одни числа — `GA_Enemy_Drink`, `GA_Enemy_LeechBite`, `GA_Enemy_HostLeap`, `GA_Enemy_TieNip`, `GA_Enemy_TieSting`, `GA_Enemy_Dock`, `GA_Enemy_Shred` |
| `Meshes` | паразит-галстук `SKM_TieParasite` на своём скелете `SK_TieParasite` / `PA_TieParasite` и его детали `SKM_TieParasite_SpareParts` / `SK_TieParasite_SpareParts`; гончая-робот на своём скелете `SK_RoboHound` / `PA_RoboHound`: `SKM_RoboHound` и её модуль `SM_RoboHound_Module`; мусорщик на своём скелете `SK_Scavenger` / `PA_Scavenger`: `SKM_Scavenger` / `_Glass` / `_Lamp`, содержимое бака `SM_Scavenger_Fill*`, детали под обшивкой `SKM_Scavenger_SpareParts` / `SK_Scavenger_SpareParts`; клещ на своём скелете `SK_Leech` / `PA_Leech`: `SKM_Leech` / `_Glass` / `_Blood`, детали `SKM_Leech_SpareParts` / `SK_Leech_SpareParts`; тела стрелков на скелете `SK_Mannequin`: `SKM_Enforcer` / `PA_Enforcer` (без головы: она — `SM_Enforcer_Head`, срез шеи `SM_Enforcer_NeckStump`, осколки `SM_Enforcer_HeadShard_*`); детали под его обшивкой — `SKM_Enforcer_SpareParts` / `SK_Enforcer_SpareParts`; паук-дрон `SKM_Arachnomant` на своём скелете `SK_Arachnomant` / `PA_Arachnomant`, детали под его обшивкой — `SKM_/SK_Arachnomant_SpareParts` (у босса так же: `<Ярус>/Common/Common/SKM_/SK_Centaur_SpareParts`); дуги `SM_ElectricArc_01..03` (исходники — `SourceArt/Characters`); баффер на своём скелете `SK_WarManager` / `PA_WarManager`, по частям: `SKM_WarManager_Demon` / `_Chair` / `_Tablet` / `_Cup` / `_Jacket` / `_Screens` / `_Mask`; призывательница на своём скелете `SK_HumanResources` / `PA_HumanResources`: `SKM_HumanResources_Demon` / `_Coat` / `_Megaphone` / `_Mask`; кастер на своём скелете `SK_CoachAffirmator` / `PA_CoachAffirmator`: `SKM_CoachAffirmator_Demon` / `_Platform` / `_Halo` / `_Mask`; босс яруса — `Tier1/Common/Common`: `SKM_Centaur`, его броня `SKM_Centaur_Armour`, `SK_Centaur` / `PA_Centaur` |
| `Animations` | клипы паразита `A_TieParasite_*` (хватка — своя на каждое тело сотрудника, удар — `_WindUp` / `_DartOut` / `_DrawBack`, стороны `_L` / `_R`, ближний `Near`, без носителя `Loose`) и `ABP_TieParasite`; его смерть `AM_TieParasite_DeathFall`, детали `A_TieParasite_SpillParts` и `ABP_TieParasite_SpareParts`; `A_Enforcer_DeathFall` и его монтаж `AM_Enforcer_DeathFall` (робот падает), `A_Enforcer_SpillParts` и `ABP_Enforcer_SpareParts` (падают детали из-под обшивки робота); клипы гончей `A_RoboHound_*`, её ходьба `BS_RoboHound_Locomotion` и анимационный блюпринт `ABP_RoboHound`; клипы мусорщика `A_Scavenger_*`, его `BS_Scavenger_Locomotion`, `ABP_Scavenger`, `ABP_Scavenger_HitRocking`, падение `AM_Scavenger_Death` и детали `ABP_Scavenger_SpareParts`; клипы клеща `A_Leech_*`, его `BS_Leech_Gait`, `ABP_Leech`, `ABP_Leech_HitRocking`, падение `AM_Leech_DeathFall` и детали `ABP_Leech_SpareParts`; клипы дрона `A_Arachnomant_*` и его анимационный блюпринт `ABP_Arachnomant` (клипы заданы в нём), падения `A_/AM_Arachnomant_Death*`, детали `A_Arachnomant_SpillParts` / `_CrashParts` и `ABP_Arachnomant_SpareParts`; гибель босса `<Ярус>/Common/Common/A_/AM_Centaur_Death`, детали `A_Centaur_SpillParts` и `ABP_Centaur_SpareParts`; клипы баффера `A_WarManager_*` и его анимационный блюпринт `ABP_WarManager`; клипы призывательницы `A_HumanResources_*` и её анимационный блюпринт `ABP_HumanResources`; клипы кастера `A_CoachAffirmator_*` и его анимационный блюпринт `ABP_CoachAffirmator`; у всех троих `A_<Модель>_DeathFall` — падение после смерти; слои качания от попаданий `ABP_Humanoid_HitRocking`, `ABP_ImpDrone_HitRocking` и `ABP_RoboHound_HitRocking` с общей пружиной `BFL_HitRocking` (заданы в блюпринтах врагов → `Body` → `Hit Layer`); клипы босса `A_Centaur_*`, его ходьба `BS_Centaur_Locomotion` и анимационный блюпринт `ABP_Centaur` в `Tier1/Common/Common` |
| `Materials` / `Textures` | `MI_TieParasite` (горящий — `MI_TieParasite_Burning`), `T_TieParasite_*` от `M_EnemyPBR_Morph` (копия `M_EnemyPBR` для мешей с формами); `MF_Burn` (край огня, общая функция `M_EnemyPBR`, `M_HairStrands`, `M_Hologram`) и `M_FX_PixelFlame` (языки пламени над ним); `M_EnemyPBR` (общий материал с текстурами) → `MI_Enforcer`, погасший `MI_Enforcer_Dark` и горящие обшивка `MI_Enforcer_Burning` и винтовка `MI_EnforcerRifle_Burning`, горящая обшивка серых врагов `MI_Grey_Burning` с однотонными `T_Grey_BaseColor` / `_ORM`, `T_Enforcer_BaseColor` (альфа — маска свечения) / `_ORM` / `_Normal`, и `MI_Arachnomant` с `T_Arachnomant_*` (горящая обшивка `MI_Arachnomant_Burning`, у босса `<Ярус>/Common/Common/MI_Centaur_Burning`) и `MI_RoboHound` с `T_RoboHound_*` так же; мусорщик — `MI_Scavenger` с `T_Scavenger_*`, от него `MI_Scavenger_Lamp`, `MI_Scavenger_Fill`, `MI_Scavenger_Burning`, стекло бака `M_Scavenger_Glass`; клещ — `MI_Leech` с `T_Leech_*`, от него `MI_Leech_Burning`, стекло и кровь бака `M_LeechGlass`, `M_LeechBlood`; `MI_ElectricArc` (дуги, от `MI_LevelTheme_Lit`); `MI_WarManager` с `T_WarManager_*`, `MI_HumanResources` с `T_HumanResources_*` и `MI_CoachAffirmator` с `T_CoachAffirmator_*` от `M_EnemyPBR`; волосы `MI_WarManager_Hair`, `MI_HumanResources_Hair`, `MI_CoachAffirmator_Hair` от `M_HairStrands`; `M_EnemyMask` (маски демонов: искажение и горение) → `MI_WarManager_Mask`, `MI_HumanResources_Mask`, `MI_CoachAffirmator_Mask` с `T_<Модель>_Mask_*`; `M_Hologram` (светящиеся экраны) → `MI_WarManager_Screens` с `T_WarManager_Screens`; босс — `MI_Centaur` с `T_Centaur_*` в `Tier1/Common/Common` |
| `Data` | `Common/Common/Common/C_MaskDistortion`: кривая рывка маски демона |
| `Effects` | системы Niagara из крупных пикселей `NS_PixelBlast`, `NS_PixelSparks`, `NS_PixelEmbers` (искры горящего демона), `NS_PixelJointSparks` (искры из суставов падающего робота), `NS_PixelDust`, `NS_PixelLeak`, `NS_PixelVolley`; их материал `M_FX_PixelSprite` → `MI_FX_Pixel*` и кадры `T_FX_Pixel*` лежат в `Materials` / `Textures` (исходники — `SourceArt/Effects`) |
| `Sounds` | звуки босса яруса `<Ярус>/Common/Common`: записи `S_<Имя>_*`, выбор из них `MS_<Имя>_*` (пресеты `MS_Boss_AnyOf`), затухание `SA_Boss`, пределы одновременных `SCon_*` (исходники — `SourceArt/Characters/<Имя>/Sounds`) |

Всё — в `Common/Common/Common`, кроме боссов (см. `Blueprints`).

## Scrap

То, что остаётся от роботов ([DeathEffects](Features/DeathEffects.md)).

| Тип | Что |
|-----|-----|
| `Blueprints` | `BP_ScrapPile` от `AScrapPile`: одна груда на всех роботов |
| `Data` | `DA_ScrapPileShape`: какие детали и где лежат в полной груде |
| `Meshes` | `SM_ScrapPiece_*`: 7 деталей набора |
| `Materials` / `Textures` | `MI_ScrapKit` от `M_EnemyPBR` с `T_ScrapKit_*`, общие для всех деталей (исходник набора — `SourceArt/Scrap/ScrapKit.blend`) |

## Recycling
Станции переработки ([ServiceRobots](Features/ServiceRobots.md)).

| Папка | Что лежит |
|---|---|
| `Blueprints` | `BP_RecyclingStation_Scrap` от `ARecyclingStation` — станция «Мусор», пока серая заготовка; `BP_RecyclingTray` — лоток, от `BP_ItemsContainer` |
| `Data` | `DA_RecyclingStation_Scrap` — что станция принимает и выдаёт; `DA_RecyclingBay` — место в отсеке для SmartObjects, одно на все станции |

## Остальные домены

Всё в `<Домен>/<Тип>/Common/Common/Common`.

| Домен | Тип | Что |
|-------|-----|-----|
| `Story` | `Chapters` | `DA_Chapter_*` (главы сюжета; их порядок — в `DA_Run_Default` → `Chapters`) |
| | `Comics` | `DA_Comic_*` (страницы и событие, на котором их показывают; список — Project Settings → Game → Story) |
| `Items` | `Blueprints` | `BP_ItemsContainer` и виды контейнеров `BP_Container_*` |
| | `Materials` | `MI_Container_*` (цвета видов контейнеров) |
| | `Definitions` | `DA_Item_*` (`UItemDefinition`: готовые предметы, которые игра выдаёт сама — батарея, душа, хлам, пистолет, гранатомёт, гаусс и апгрейды оружия, предохранитель `DA_Item_Fuse`; Project Settings → Game → Game Items) |
| | `LootModifiers` | `DA_ItemMod_*` (что редкость добавляет предмету) |
| | `Rarities` | `DA_Rarity_*` |
| | `LootTables` | `DA_LootTable_*` |
| | `SlotLayouts` | `DA_InventorySlots` (слоты инвентаря персонажа и их области; Project Settings → Game → Item Build) |
| | `Icons` | `T_Icon_*` (Nearest, без мипов; ставятся в предметы руками) |
| `UI` | `Widgets` | `BP_HUD`, `BP_InteractionHint`, `BP_InteractionItem`, `BP_KeyHint` |
| | `Fonts` | `F_VT323`, `FF_VT323_Regular` |
| | `Textures` | `T_UI_Frame`, `T_UI_CellSeal`, `T_UI_KeyCard`, рамка и гексагон предмета `T_UI_ItemFrame` / `T_UI_ItemPlate`, стрелка выхода `T_UI_PortArrow` (сглаженная: её поворачивают), белые значки 7×7 ролей `T_Role_*` и видов предметов `T_Kind_*` |
| | `Materials` | `M_PP_InteractionOutline` (контур выбранного предмета и оглушённого врага) |
| `Characters` | `Blueprints` | `BP_FirstPersonCharacter`, сотрудник офиса `BP_OfficeWorker`, надпись на месте исчезнувшего `BP_LaidOffSign` (плашка — `Characters/Materials`: `M_LaidOffSign`) |
| | `Abilities` | абилки игрока, которые не атакуют: `GA_Dodge`, `GA_StompJump`, `GA_Rebirth`, `GA_SoulRebirth` |
| | `Meshes` | манекены `SK_Mannequin`, `SKM_Manny_Simple` / `SKM_Quinn_Simple`, `PA_Mannequin`; сотрудники на `SK_Mannequin`: тела `SKM_OfficeWorker_<тело>`, части `SKM_OfficeWorker_Hair_*` / `_Beard_*` / `_Glasses_*` / `_Head_*`, импланты `_Implant_*` (исходники — `SourceArt/Characters/OfficeWorkers`) |
| | `Animations` | `ABP_*`, `AM_*`, `BS_*`, `AO_*`, клипы `MM_*` / `MF_*` (`MF_Unarmed_Idle` и `MF_Unarmed_Walk_Fwd` — покой и ходьба сотрудников, `A_OfficeWorker_LedWalk` / `LedStand` — ведомого паразитом, выбирает `ABP_OfficeWorker`); ходьба с винтовкой `BS_Rifle_Locomotion` |
| | `AnimSets` | `DA_AnimSet_*` |
| | `Kits` | `DA_OfficeWorkerKit` (части, палитры и правила облика сотрудников) |
| | `Activities` | `DA_OfficeWorkerActivity_*` (занятия сотрудников) |
| | `Rigs` | `CR_Mannequin_Body`, `CtrlRig_FPWarp` |
| | `Materials` / `Textures` | манекены, `MI_FirstPersonColorway`; пряди волос для всех персонажей `M_HairStrands` (цвет `Tint`, средний цвет нарисованных прядей `TintSource`) и атлас `T_HairStrands_*`; сотрудники: `M_OfficeWorker` → `MI_OfficeWorker_<тело>`, `MI_OfficeWorker_HeadParts` с `T_OfficeWorker_*`, импланты `M_OfficeWorkerImplant` → `MI_OfficeWorker_Implants`, волосы, брови и бороды `MI_OfficeWorker_Hair` / `_Brows` / `_Beard_*` от `M_HairStrands` |
| `Weapons` | `Blueprints` | `BP_ShotProjectile`, `BP_GrenadeProjectile`, `BP_TargetDummy`, `GA_PrimaryAttack`, `GA_PistolAttack`, `GA_GrenadeLauncherAttack`, `GA_GaussAttack`, `GA_SplitterAttack`, `GA_WeaponCooling`, `GA_Shield`, `GA_NovaShield`, `GA_ShieldCooling` |
| | `Meshes` / `Materials` / `Textures` | винтовка (`SKM_Rifle`, `SK_Rifle`, `PA_Rifle`, `M_Rifle`, `T_Rifle_*`), дым заклинившего оружия `MI_WeaponSmoke` |
| `Input` | `Actions` | `IA_*` (игры и шаблонные) |
| | `Contexts` | `IMC_*` |
| | `Blueprints` | `BPI_TouchInterface` |
| `Framework` | `Blueprints` | `BP_FirstPersonGameMode`, `BP_FirstPersonPlayerController`, `BP_PlayerCameraManager` |
| `NeoPlasma` | `Blueprints` / `Meshes` / `Materials` / `Textures` | ядро НеоПлазмы `BP_NeoPlasmaCore`, лужи `BP_NeoPlasmaPool` и `BP_NeoPlasmaPool_Tank`, контейнер `BP_NeoPlasmaContainer` (`SM_NeoPlasmaContainer_*`, `MI_NeoPlasmaContainer`, `T_NeoPlasmaContainer_*`), `SM_NeoPlasmaCore`, `M_NeoPlasma` / `MI_NeoPlasma`, статус `GE_Plasmed` и слой на теле `M_PlasmedOverlay`, печать `T_NeoPlasma_Seal` |
| `Materialization` | `Blueprints` / `Materials` / `Meshes` / `Textures` / `Data` | круг появления и исчезновения: `BP_MaterializationCircle`, `M_Materialization*`, функция тела `MF_Materialize`, `SM_Materialization*`, знак `T_MaterializationSign`, кривая подъёма `C_MaterializationRise` |
| `Blood` | `Rules` / `Blueprints` / `Materials` | числа крови `DA_BloodRules`, лужа `BP_BloodPuddle`, кровь `MI_BloodPuddle` |
| `Prototyping` | `Meshes` / `Materials` / `Textures` | шаблонные `SM_Cube` / `SM_Ramp`…, сетка `M_PrototypeGrid`, `MI_PrototypeGrid_*` (серые коробки) |
| `Balance` | `Presets` | `DA_Preset_*` — сетапы лаборатории баланса, только для редактора |
| `ThirdParty` | `PA_UrbanCity/<Materials|StaticMeshes|Textures>` | используемая часть пака (`SourceArt/PackSubset`) |

`Collections` и `Developers` — служебные папки редактора, вне правила.

## Как переносить

Руками в редакторе (скриптов переноса нет — см. [RemoveGenerators](Features/RemoveGenerators.md)):
1. Пути в коде и конфигах (`grep` по старой папке в `Source`, `Config`, `Docs`, `CLAUDE.md`) поменять заранее и собрать
   проект — дефолты классов должны ссылаться уже на новые пути, иначе движок отменяет перенос.
2. Перенести ассеты в Content Browser одним действием (выделить всё, перетащить в новую папку): перенос по частям терял
   ссылки наборов тайлов на свои тайлы. Карту с внешними актёрами (OFPA) переносить открытой, иначе переедут не все актёры.
3. На старой папке — Fix Up Redirectors in Folder; затем удалить пустые папки.
4. Проверка: в `Source` / `Config` нет старых путей, Reference Viewer наборов тайлов и карт показывает те же связи,
   `-run=CompileAllBlueprints` без `Failed to load`, все тесты.
5. Пересохранённая карта может потерять навмеш (PIE без навигации — враги стоят): открыть карту, Build → Build Paths,
   сохранить.

`Lvl_Lobby` / `Lvl_Rooms` / `Lvl_TileWorkshop` содержат строку `/Game/FirstPerson/Lvl_FirstPerson` — след создания из шаблона,
не ссылка.

Не запускать `-run=ResavePackages -FixupRedirects`: он удаляет и редиректоры в установке движка.
