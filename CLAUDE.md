# TypicalShooter

Roguelike arena shooter on Unreal Engine 5.8 (C++). The distinguishing feature is an
unusual inventory implementation: items are placed on a hexagonal grid (axial coordinates from the
`HarhalHexagonalGrid` plugin).
The game concept is still rough; details will be added as they settle.

Communicate with the user in Russian; code, identifiers and commit messages in English.

## Engine & build

- Engine: UE 5.8, installed at `C:\Program Files\Epic Games\UE_5.8`.
- Primary module: `TypicalShooter` (Runtime). Project plugin: `HarhalHexagonalGrid` (Runtime).
- Engine plugins in use: GameplayAbilities (GAS), GASToolsets, StateTree, GameplayStateTree, SmartObjects,
  TargetingSystem, AbilitySystemGameFeatureActions, ModelingToolsEditorMode.
- Unreal MCP (Epic's experimental `ModelContextProtocol` plugin, editor-only) + toolsets
  (Editor, UMG, GameplayTags, StateTree, AutomationTest, LiveCoding, ConfigSettings). The editor
  auto-starts an HTTP MCP server at `http://127.0.0.1:8000/mcp` (set in
  `Config/DefaultEditorPerProjectUserSettings.ini`); Claude Code connects via `.mcp.json`
  (server `unreal-mcp`). Tools are only available while the editor is open.
- Claude Code plugin `unreal-engine-skills-for-claude-code@claude-plugins-official` (Epic, MIT) is
  enabled in `.claude/settings.json`: provides the `unreal-mcp` skill (how to drive the editor via
  `list_toolsets` / `describe_toolset` / `call_tool`) and a SessionStart hook that needs bash
  (Git Bash) on PATH.

### Editing assets through Unreal MCP (learned in practice)
- Widget trees: `UMGToolSet` (`GetWidgets`, `AddWidget`, `WrapWidgets`, `ToggleWidgetAsVariable`,
  `CompileWidgetBlueprint`); widget/slot properties via `ObjectTools.get/set_properties`.
- Graphs: `BlueprintTools.read_graph_dsl` to read; edit with `find_nodes` / `get_node_infos` /
  `delete_node` / `create_node` / `connect_pins`. Nodes with stale pins can't be refreshed — delete,
  compile (so new variables enter the class), then recreate. A new widget variable's getter may be
  missing from `find_node_types`, but `create_node "Variables|<BP>|Get<Name>"` still works.
  `read_graph_dsl` adds an unlinked `<Event>_Event_0` for every "Assign On..." node: delete those before saving.
  So even reading marks the blueprint as changed: read graphs in an editor of your own, not in the one the user has open.
- `FInstancedStruct` JSON: `{"_structType": "/Script/Module.Struct", "field": ...}` (camelCase).
  Arrays are applied as diffs: `reset_properties` first, then set the full array.
- Saving: `AssetTools.save_assets` with package paths. Level-placed actors (One File Per Actor) only
  save via `save_assets` with an empty list (= all dirty packages) — check `git status` afterwards.
- Runtime check: `EditorAppToolset.StartPIE/StopPIE` + `LogsToolset.GetLogEntries`;
  C++ changes while the editor is open: `LiveCodingToolset.CompileLiveCoding`, in a queue editor only with `livecoding=yes`
  (it makes every build of the other sessions wait).

**Several Claude sessions share this computer.** Start every build, headless run and editor through the queue
`%LOCALAPPDATA%\UnrealQueue\uq.ps1` (`status` / `build` / `test` / `editor` / `run` / `wait`; manual: "Очередь за Unreal" in
`Docs/Technical/Tools.md`), in the foreground with a tool timeout of 10 minutes (the work dies with the call): on exit code 75 call `wait <id>` at once.
The raw commands below are what it runs.

**Save usage limits.** Everything printed into the context is paid for again and again: search first (`grep -n`), then read only the
needed lines; no whole-file `cat`, cut long output and logs (`head`, `tail`, a filter). One session does one task: do not
repeat the reading or checks another session already did for it. This never means skipping checks; when to run which
tests is said in "Testing (TDD)".

Build editor target from the command line (close the editor first or use Live Coding instead):

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" TypicalShooterEditor Win64 Development -Project="$PWD\TypicalShooter.uproject" -WaitMutex
```

Regenerate IDE project files (`.sln` / `.slnx` are gitignored):

```powershell
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" -projectfiles -project="$PWD\TypicalShooter.uproject" -game -engine
```

## Source layout

- `Source/TypicalShooter/` — template base classes (`TypicalShooterGameMode`, `PlayerController`,
  `CameraManager`) from the UE First Person template.
- `Source/TypicalShooter/Public|Private/` — custom gameplay code:
  - Inventory core: `InventoryComponent`, `InventoryArray` (likely FastArray replication),
    `InventoryItem`, `InventoryItemManifest`, `ItemFragment`, `ItemsContainer`.
  - `InteractionComponent`, `TS_GAS`, `TypicalShooterCharacter`.
  - `UI/` — inventory UI in MVP style (`*_Model`, `*_Presenter`, `*_View`), plus Slate widgets
    (`UI/Slate/InventoryGrid*`) wrapped by UMG (`UI/Widget/InventoryGridWidget`).
- `Source/TypicalShooterEditor/` — editor-only module (depends on the game module, never the other way): asset editor
  windows of level tiles / sets / styles (`LevelTileEditor/`) and of items (`ItemEditor/`), its tests in `Private/Tests/`.
- `Plugins/HarhalHexagonalGrid/` — **git submodule** (separate repository): user's own hex-grid
  library: axial coords (`HhAxialCoord`), grid math (`HhGridFunctions`), Slate panel (`HhGridPanel`)
  + UMG wrapper (`HhGridPanelWidget`), `HhGridPlane`. See "Git" for the submodule workflow.
- `Content/` — laid out by `Docs/ContentLayout.md`, the only description of the layout (keep it current: updated at the end
  of every feature, before the PR). Uses One File Per Actor (`__ExternalActors__`, `__ExternalObjects__`).

Note: `Build.cs` adds the module root to `PublicIncludePaths`, so headers there are included by bare filename.

## Conventions

Full rules with their reasons: `Docs/Conventions.md` (naming, content, code) and `Docs/Testing.md` (tests). The short form:

- Follow Unreal coding standard (prefixes `U/A/F/S/E/I`, `UPROPERTY`/`UFUNCTION` reflection).
- Code uses the design's words (doc says "reward room" → `RewardRoom`, not `Secret`); a renamed design term is renamed in
  code too, with `[CoreRedirects]` in `DefaultEngine.ini`; a dropped concept is deleted, not left as a default value.
  No method names that hide engine virtuals (`Activate` on a component); file name = its class / test; no new `warning C`.
- **Content is the truth and is edited by hand.** There are no content generators (`-run=Apply*Content`,
  `ImportHudAssets`, `SourceArt` scripts were removed): never add a committed commandlet / script that creates or rewrites
  assets, never keep a C++ table of what assets "should" contain. A one-off scaffold (copy a map, make similar assets) is
  an uncommitted throwaway. Before removing a C++ default that a blueprint relies on, write the value into the asset.
- **No constant numbers or strings in C++** (no literals in logic, no `constexpr` / `static const` values, no working values as
  `UPROPERTY` defaults or in constructors, no asset paths): values live in the object's data asset / blueprint, project-wide
  ones in Project Settings written to `DefaultGame.ini`; sizes, timings, limits, colours, texts, socket and material parameter
  names included. A missing required value is caught by `IsDataValid`. Only exceptions: neutral 0 / 1 / -1 / empty, numbers of
  a mathematical formula itself (half, sqrt(3) of a hex), names the engine wants in code (subobjects, native tags, console
  commands, `UPROPERTY` meta), log / assert messages and validation problems (`PROBLEM_TEXT`, `Content/ProblemText.h`), tests. No code breaks
  this since 2026-12-23: `CodeStructure.Project.NoConstants` fails on the first constant (its table of known ones stays empty).
- Everything added to a level is a tile or stands in a slot of a tile; nothing is put into a cell on its own.
- Level tiles are mutually exclusive: every placement claims its cells in the shared `FLevelCellOccupancy`, no pairwise
  exclusion checks; mechanisms / puzzle triggers are slot objects and claim none.
- Small modular files: one responsibility per file pair (~300-400 lines, functions ~40), a minimal header, internals hidden in
  the `.cpp`, one-way dependencies, testable on its own; one class spread over several `.cpp` files is not modularity.
  Guarded by `TypicalShooter.CodeStructure.*`; the older violations in `Tests/CodeStructureKnown.h` may only shrink.
- C++ for systems: shared state, rules, replication. How a particular object (door, trigger, mechanism, cab...) behaves and
  looks is written in its blueprint through the class's API: server commands that answer whether they worked, pure queries,
  events on every machine (with `bInstant` for the initial state). Rules a level relies on stay inside the C++ commands.
- Keep the hex-grid plugin independent of game code (no dependency on `TypicalShooter`).

## Feature documentation

- **One fact, one place.** A feature's behaviour, status and open tasks are written only in its doc under
  `Docs/Features/` (in Russian; `README.md` is a plain index, `_Template.md` the template). There is no other status
  table or task list, and `CLAUDE.md` holds rules and a map, no feature descriptions. Open tasks are `- [ ]` items in the
  doc's "Открытые задачи"; list them all with `git grep -n -- "- \[ \]" Docs/Features`.
- Keep the docs in sync: when a change alters a feature's behaviour, controls, content setup, tests or open
  tasks, update that feature's doc (status, sections, "Сверено с кодом" date) in the same commit.
  A new feature gets a new doc from the template plus a line in the index.
- `Docs/Technical/` (in Russian, rules in its `README.md`) holds the technical docs, updated in the same commit as the code:
  `Algorithms.md` (algorithms used, why, links to articles — open and check a link before adding it), `Patterns.md`
  (design patterns catalogue and how to choose), `Tools.md` (manual: editor windows, commandlets, console, settings, scripts),
  `Api.md` (manual: entry points of the systems and their contracts). Check them before inventing something new.

- Art direction (`Docs/ArtDirection.md`, in Russian): environment and props are low poly styled as retro pixel art;
  characters are detailed stylised PBR models at the level of the reference robot HR-ENF/07 (`SKM_Enforcer`); high-contrast
  colours for readability, setting = demons / hell / occultism × cyberpunk / corporate futurism. Check any new visual asset against
  it (realistic meshes are out; their animations are fine). Grey box placeholders stay minimal (a tint, one or two shapes,
  an accent colour); ask before building anything more detailed out of primitives.

## Feature workflow

Features are built on a `feature/<name>` branch in small test-first iterations (one focused commit
each, code split into small files/functions), with requirements and an iteration plan kept in the
feature's doc and updated as they change; finished features are merged into `main`. The project skill
`.claude/skills/feature-workflow` (`/feature-workflow start|next|status|finish`) describes the steps.

- Design before code: finish the design with the user, ask whether anything is left to decide, and start building only after
  an explicit go; a written doc is not a go.
- Choosing and discussing design patterns with the user is part of the planning stage; the decision goes into the feature's
  doc ("Шаблоны проектирования").

## Testing (TDD)

- Work test-first: for any new behaviour or bug fix, write a failing automation test first, run it
  and see it fail for the expected reason, then implement until it passes.
- Tests live in `Source/TypicalShooter/Private/Tests/` (plugin: `Plugins/<Plugin>/Source/<Module>/Private/Tests/`),
  named `TypicalShooter.<Area>.<Case>`, guarded by `WITH_DEV_AUTOMATION_TESTS`.
- Pure logic (hex math, inventory array, fragments, presenters): fast `IMPLEMENT_SIMPLE_AUTOMATION_TEST`
  without a world. Gameplay / UI flow: PIE tests like `TypicalShooter.Inventory.UIFlow` (start PIE,
  feed keys via `UGameViewportClient::InputKey`); keep these for end-to-end scenarios.
- Run via Unreal MCP `AutomationTestToolset` (`DiscoverTests` → `RunTests` → `GetTestResults`);
  While working, run only the suites of what you change. The whole `TypicalShooter.` + `HarhalHexagonalGrid.` suites run
  once at the end, before the last commit of the task, and must pass there (they take 8-9 minutes and hold the queue).
  Each feature doc lists its suites and shared fixtures ("Тесты"). Bare-world fixtures: `FWorldFixture(true)` marks the
  world as playing and `Tick` steps it (bumps `GFrameCounter`, since tick functions run once per engine frame).
  `TypicalShooter.Replication.*` (reflection guard: nothing replicated — incl. `FInstancedStruct` contents such as
  item fragments — may reach a `TMap` / `TSet` without a native `NetSerialize`; generic net serialization logs
  `Replicated TMaps are not supported.` and drops it — see `FShotDamage::NetSerialize`).
- Headless alternative (editor closed, also runs the PIE test):
  `UnrealEditor-Cmd.exe <uproject> "-ExecCmds=Automation RunTests TypicalShooter.+HarhalHexagonalGrid.;Quit" -unattended -nopause -NullRHI -abslog=<file>`
  and grep the log for `Test Completed. Result=`. Every test must pass under `-NullRHI` (nothing is painted there: UI logic in
  `NativeTick` / `NativePaint` never runs, see `Docs/Testing.md`); screenshots are only saved in a rendering editor. PIE tests use the editor play settings; to run them as listen
  server without touching the user's settings add
  `"-ini:EditorPerProjectUserSettings:[/Script/UnrealEd.LevelEditorPlaySettings]:PlayNetMode=PIE_ListenServer,[/Script/UnrealEd.LevelEditorPlaySettings]:PlayNumberOfClients=2"`.
  PIE tests take their world from `Tests/PIETestWorld.h` (`FindAuthority` = first non-client PIE world; with listen
  server there are several PIE worlds). Single-player scenarios remove the other clients' pawns on every poll
  (`RemoveOtherPlayerPawns`; clients join after PIE starts), see `Enemies.Coordination.Flow`.
- Rules (`Docs/Testing.md`): test names are leaves (`Tests.NamesAreLeaves`); content tests check rules of the hand-edited
  assets, never exact values or a C++ copy of them; test-only helpers / data live in `Private/Tests/` fixtures; keys come from
  the input assets (`Tests/InputTestKeys.h`: `InputTestKeys::Keyboard(TEXT("IA_Interact"))`, direction keys of axis actions
  excepted); every PIE test loads its own map (`TestMaps::StartPIE(TestMaps::Sandbox)`, `Tests/TestMaps.h`; `Lvl_TestSandbox`
  is the tests' copy, `Lvl_FirstPerson` is free for hand editing) and never restores one; UI logic is event-driven so it
  runs under `-NullRHI`.
- Building while *any* editor with Live Coding runs fails ("Unable to build while Live Coding is
  active"), even for another checkout/worktree; queue editors are opened without it. Copying a file back with `Copy-Item` keeps its old
  timestamp, so UBT may skip it — touch it first.
- New test files / UFUNCTIONs need a full build with the editor closed; edits to existing test
  bodies can go through `LiveCodingToolset.CompileLiveCoding`.
- Unity builds merge .cpp files: no file-scope `using namespace` or short global names in tests.
- Gotcha: `TInstancedStruct<FItemFragment>::Make(DerivedLvalue)` picks the variadic overload and
  slices to the base type — always write `Make<FDerived>(Value)`.
- Never weaken or delete a failing test to make it pass; if behaviour intentionally changes, update
  the test first.

## Git

- `.uasset` / `.umap` and binary media go through Git LFS (see `.gitattributes`). Not `lockable`:
  there is no LFS lock server, and lockable files are checked out read-only (the editor can't save).
- Never commit `Binaries/`, `Intermediate/`, `Saved/`, `DerivedDataCache/`, generated `.sln`,
  IDE folders or `Content/Developers/`.

### HarhalHexagonalGrid submodule
- `Plugins/HarhalHexagonalGrid` is a submodule with its own history (no Git LFS there; the icon is a
  plain binary). Clone this project with `git clone --recursive`, or run
  `git submodule update --init` after cloning.
- Changing the plugin is two commits: commit (and push) inside `Plugins/HarhalHexagonalGrid` first,
  then commit the updated submodule pointer in this repository. Never leave the main repo pointing at
  a plugin commit that only exists locally once a real remote is used.
- Plugin commit messages describe plugin changes only; game changes go to this repository.
- Remotes (public, GitHub account `harhal`; `gh` CLI at `C:\Program Files\GitHub CLI\gh.exe`):
  project https://github.com/harhal/TypicalShooter, plugin https://github.com/harhal/HarhalHexagonalGrid.
  Push the plugin before pushing a main-repo commit that points at a new plugin commit.

## Architecture (custom code)

A map only: one or two lines per system. How it works, its status and open tasks live in the linked doc
(`Docs/Features/`); read it before changing the system and do not copy its contents here. Entry points and contracts:
`Docs/Technical/Api.md`.

| System (code) | In short | Doc |
|---|---|---|
| Items (`ItemFragment`, `InventoryItem`) | manifest of instanced-struct fragments → replicated `UInventoryItem` | `Items.md` |
| Inventory (`InventoryComponent`, `InventoryArray`, `InventoryLayout`) | hex grid, server-only mutations, one layout event per operation | `Inventory.md`, `HexGrid.md` |
| Containers, interaction (`ItemsContainer`, `Interaction/`) | world containers; candidate list in the HUD, E uses the selected one | `ItemsContainer.md`, `Interaction.md` |
| Inventory screen, UI (`UI/`) | MVP (model interfaces → presenters → Slate views), screen built in C++, client requests via RPC | `InventoryUI.md` |
| Bases and upgrades (`ItemBuild/`, `ItemAbilities/`, `Weapons/`, `Shield/`, `Curses/`, `Stats/`, editor `ItemEditor/`) | an item in a slot is a base, items at its ports upgrade it; heat instead of ammo; item abilities and their triggers | `ItemUpgrades.md` |
| Office workers (`OfficeWorkers/`) | background people put together from parts of a kit by a seed, the same on every machine | `OfficeWorkers.md` |
| Shooting (`Shooting/`) | projectiles, damage and its receivers for everyone; the attribute attack is the enemies' | `Shooting.md` |
| Push and stun (`Push/`, bars `UI/CombatHud/EnemyBars*`) | one common way to push anybody; what an enemy does not accept builds up as stun; bars over the enemies, an outline by the custom stencil | `PushAndStun.md` |
| NeoPlasma cores, things in the hands (`NeoPlasma/`, `Carry/`) | one rolling, exploding core dropped by drones and carried by hand; its blast leaves a burning pool | `NeoPlasma.md` |
| Blood, leech (`Blood/`, `Enemies/Types/EnemyLeech`) | wounds leave puddles; the leech robot drinks them and bites who shoots it | `BloodAndLeech.md` |
| Tie parasite (`Enemies/Types/EnemyTieParasite`, `OfficeWorkers/OfficeWorkerDriveComponent`) | a robot tie that sits on a worker's neck and drives them; the worker is only its transport | `TieParasite.md` |
| Loot (`Loot/`) | finds rolled from item definitions, modifiers, rarities, tables; seeded and deterministic | `LootGeneration.md` |
| Movement, animation (`Movement/`, `Animation/`) | sprint ability, movement attributes, body and first person arms anim instances | `Locomotion.md` |
| Enemies (`Enemies/`) | a StateTree per type that uses GAS abilities (`UEnemyAbility`), group director with attack tokens, tactics and five types | `Enemies.md`, `EnemyBehaviorTrees.md`, `EnemyCoordination.md`, `EnemyTactics.md`, `BufferBody.md`, `SummonerBody.md`, `CasterBody.md`, `ScavengerBody.md`, boss of level 1: `BossCentaur.md` |
| Materialization (`Materialization/`, `Enemies/EnemyMaterializationComponent`) | a rising circle makes an actor appear or vanish; an enemy in it is invulnerable and waits | `Materialization.md` |
| Service robots, recycling stations (`Recycling/`, `Enemies/ServiceRobots/`, `Enemies/Types/EnemyScavenger`) | robots collect cargo and bring it into a station of their shape, which turns it into items in its tray; they attack only with a reason | `ServiceRobots.md` |
| Level rooms, puzzles, structures, shop (`LevelGen/Rooms/`, `Shop/`) | a pure plan of blocks and doors built by `ALevelRoomsBuilder` | `LevelRooms.md`, `ArenaPuzzles.md`, `PuzzleSlots.md`, `LevelStructures.md`, `LevelGenerationRules.md` |
| Level tiles (`LevelGen/Tiles/`, editor `LevelTileEditor/`) | a tile is a blueprint class with a role, sets, one tile per cell, validation and editor windows | `TileActor.md`, `LevelTiles.md`, `TileOccupancy.md`, `CoreEditor.md` |
| Boss arena, key card (`LevelGen/LevelKeyCard`, `Rooms/LevelRoomsBuilderArenas`) | the run level's boss on the biome's boss arena ends the main route; his key card powers every exit lift | `BossArena.md`, `ArenaCores.md` |
| Tile states, lamps (`LevelGen/States/`, `StateIndicators/`) | broken / sealed / awaiting power / ready and power links | `TileStates.md`, `StateIndicators.md` |
| Run, biomes (`Run/`) | run definition, biome and room style assets, enemy / loot level | `Run.md`, `RunBiomes.md`, `BiomeSettings.md` |
| Game loop, meta (`GameLoop/`, `Meta/`) | lobby → run → lobby, death, pause menu, saved meta progress | `GameLoop.md` |
| Story: chapters, comics (`Story/`, `GameLoop/StoryIntro`, `GameLoop/ComicScreenComponent`) | saved story events pick the chapter; it sets the last boss and opens biomes; a comic belongs to an event | `ChapterEnding.md` |
| HUD (`UI/Style/`, `UI/CombatHud/`) | one place for looks; combat HUD is MVP without per-frame polling | `HudStyle.md` |
| Balance lab (`TypicalShooterEditor/BalanceLab/`) | predicts fights with the game's formulas: a changed attack cycle, shield, heat or item build rule changes there too | `BalanceLab.md` |
| Settings and values | no values in code: `U*Settings` pages → `DefaultGame.ini`, per-object ones in assets | `NoConstantsInCode.md`, `Docs/Technical/Tools.md` |

Verify blueprints headlessly with:
`UnrealEditor-Cmd.exe <uproject> -run=CompileAllBlueprints -unattended -nopause -NullRHI -stdout`
