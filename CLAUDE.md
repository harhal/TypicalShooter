# TypicalShooter

Roguelike arena shooter on Unreal Engine 5.8 (C++). The distinguishing feature is an
unusual inventory implementation: items are placed on a hexagonal grid (axial coordinates from the
`HarhalHexagonalGrid` plugin).
The game concept is still rough; details will be added as they settle.

Communicate with the user in Russian; code, identifiers and commit messages in English.

## Engine & build

- Engine: UE 5.8, installed at `C:\Program Files\Epic Games\UE_5.8`.
- Primary module: `TypicalShooter` (Runtime). Project plugin: `HarhalHexagonalGrid` (Runtime).
- Engine plugins in use: GameplayAbilities (GAS), GASToolsets, StateTree, GameplayStateTree,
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
- `FInstancedStruct` JSON: `{"_structType": "/Script/Module.Struct", "field": ...}` (camelCase).
  Arrays are applied as diffs: `reset_properties` first, then set the full array.
- Saving: `AssetTools.save_assets` with package paths. Level-placed actors (One File Per Actor) only
  save via `save_assets` with an empty list (= all dirty packages) — check `git status` afterwards.
- Runtime check: `EditorAppToolset.StartPIE/StopPIE` + `LogsToolset.GetLogEntries`;
  C++ changes while the editor is open: `LiveCodingToolset.CompileLiveCoding`.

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
  windows of level tiles / sets / styles (`LevelTileEditor/`), its tests in `Private/Tests/`.
- `Plugins/HarhalHexagonalGrid/` — **git submodule** (separate repository): user's own hex-grid
  library: axial coords (`HhAxialCoord`), grid math (`HhGridFunctions`), Slate panel (`HhGridPanel`)
  + UMG wrapper (`HhGridPanelWidget`), `HhGridPlane`. See "Git" for the submodule workflow.
- `Content/` — laid out by `Docs/ContentLayout.md` (keep it current: updated at the end of every feature, before the PR):
  `/Game/<Domain>/<Type>/<Tier|Common>/<Biome|Common>/<Room|Common>/<Asset>`, the type of a level asset from its name prefix
  (`ContentLayout::GetLevelsType`; code `Public|Private/Content/ContentLayout`). Domains: `Levels` (styles, tile sets, tiles,
  slot objects, prefabs, encounters, biomes, materials, runs, maps), `Enemies`, `Items` (loot, icons), `UI` (widgets, fonts),
  `Characters` (mannequins, animations, player BP), `Weapons`, `Input`, `Framework` (game mode, controller), `Prototyping`, `Balance` (balance lab presets, editor only);
  shared assets in `<Domain>/<Type>/Common/Common/Common` (`ContentLayout::GetSharedPath`); bought packs in
  `ThirdParty/<Pack>` (doc `Docs/Features/ContentLayout.md`).
  Template variants, unused template weapons / animations and the old inventory UI were removed (`Docs/ContentCleanup.md`).
  Uses One File Per Actor (`__ExternalActors__`, `__ExternalObjects__`).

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

- `Docs/Features/` holds living per-feature docs (in Russian): `README.md` is the index with a status
  table, `_Template.md` the template for new features.
- Keep them in sync: when a change alters a feature's behaviour, controls, content setup, tests or open
  tasks, update that feature's doc (status, sections, "Сверено с кодом" date) in the same commit.
  A new feature gets a new doc from the template plus a row in the index.
- `Docs/Technical/` (in Russian, rules in its `README.md`) holds the technical docs, updated in the same commit as the code:
  `Algorithms.md` (algorithms used, why, links to articles — open and check a link before adding it), `Patterns.md`
  (design patterns catalogue and how to choose), `Tools.md` (manual: editor windows, commandlets, console, settings, scripts),
  `Api.md` (manual: entry points of the systems and their contracts). Check them before inventing something new.

- Art direction (`Docs/ArtDirection.md`, in Russian): low poly styled as retro pixel art, high-contrast colours for
  readability, setting = demons / hell / occultism × cyberpunk / corporate futurism. Check any new visual asset against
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
  the whole `TypicalShooter.` + `HarhalHexagonalGrid.` suites must pass before a commit.
  Existing suites: `TypicalShooter.Inventory.Core.*` (bare game world, no PIE; shared fixture in
  `Private/Tests/InventoryTestFixture.h`), `TypicalShooter.Inventory.UI.*` (presenter + Slate grid /
  info view without a window), `TypicalShooter.Inventory.UIFlow` (PIE), `HarhalHexagonalGrid.*` (pure math),
  `TypicalShooter.Shooting.*` (bare world, `Private/Tests/ShootingTestFixture.h`; `FWorldFixture(true)` marks
  the world as playing and `Tick` steps it — bumps `GFrameCounter`, since tick functions run once per engine
  frame; attack tests share `ShootingAbilityFixture.h`, which counts shots by spawned projectiles), `TypicalShooter.Shooting.Flow` (PIE),
  `TypicalShooter.PowerSources.*` (bare world, `Private/Tests/PowerSourcesTestFixture.h`; `PowerGridTest::FArmed` has slot
  cooldowns and receiver charging, its test receivers a 1000-round magazine loaded at once),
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
  active"), even for another checkout/worktree. Copying a file back with `Copy-Item` keeps its old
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

- **Items**: `FInventoryItemManifest` = array of `TInstancedStruct<FItemFragment>`; look fragments up
  with `GetFragmentOfType<T>()` or by tag with `GetFragment<T>(Tag)`. Fragments: `FGrid_ItemFragment`
  (`Size`), `FInfo_ItemFragment` (`DisplayName`, `Description`, `Icon` — feeds the UI).
  `ManifestItem()` creates a `UInventoryItem` (UObject, replicated as a subobject).
- **Inventory**: `UInventoryComponent` owns `FInventoryArray` (FastArraySerializer of
  `{Item, FHhAxialCoord Location}`, linear lookups, one item per cell) and broadcasts
  added/removed/moved delegates on server and clients. The grid is a hex of `GridRadius` (replicated, server `SetGridRadius`; default 2 =
  19 cells; `IsLocationInBounds`, `FindFreeLocation` in spiral order). Mutations
  (`AddItem/RemoveItem/MoveItem/TransferItem/TransferItemToFreeLocation`) are **server-only**.
  `TransferItem` moves within or between inventories; an occupied target cell swaps the two items;
  between inventories the item is re-created via `UInventoryItem::CloneFor` (manifest + instance state:
  `Rotation`, power grid).
  `FInventoryArray`'s copy operations deliberately skip its `Owner` (BP actors copy component
  properties from the CDO; regression test `Core.OwnerSurvivesArchetypeCopy`).
- **Layout events** (`InventoryLayout.h`): besides the per-item delegates (used by the UI presenter, may see
  intermediate states), `UInventoryComponent::GetLayoutChangedDelegate()` / BP `OnLayoutChanged` fire **once
  per atomic operation**, when the inventory is consistent, with an `FInventoryLayoutChange` = placement
  changes + rotation changes (`RotateItem`, server-only) + per-item neighbour changes (hex distance 1, `GainedNeighbors` / `LostNeighbors`, reported from both
  sides). Computed by diffing against the last reported layout (`InventoryLayout::Diff`). Server: every
  mutation opens a `FScopedLayoutBatch` (transfer/swap = one event per inventory); wrap multi-step operations
  explicitly (`ServerTakeItems` does). Clients: flushed in `FInventoryArray::PostReplicatedReceive`.
  Queries: `GetNeighborItems(Location)`, `GetItemNeighbors(Item)`. Item adjacency will drive gameplay later.
- **Client requests**: UI calls `IItemsContainer_Model::RequestTransferItem` → `UInventoryComponent`
  routes it to the first local `ATypicalShooterPlayerController::RequestTransferItem` →
  `ServerTransferItem` RPC (validates `CanAccessInventory`: own pawn's inventory, or an
  `AItemsContainer` within `SphereCollision` radius + `AccessRangeTolerance`). `TakeSelectedItem` /
  `TakeAllFromOpenedContainer` → `ServerTakeItems` (to the pawn's first free cells).
  `ATypicalShooterCharacter` has its own `InventoryComponent`.
- **World**: `AItemsContainer` (implements `IPlayerInteractive` and `IItemsContainer_Model`, forwarding
  to its `InventoryComponent`) fills its inventory from `ItemsManifest` on the server, laying items out
  in a hex spiral. Two `BP_ItemsContainer` instances are placed in `Lvl_FirstPerson` (and in the tests' copy `Lvl_TestSandbox`).
- **Interaction** (`Public|Private/Interaction/`, doc `Docs/Features/Interaction.md`): `UInteractionComponent` on the
  character does an async sphere overlap on `ECC_GameTraceChannel2` ("PlayerInteraction") every tick and keeps the
  `IPlayerInteractive` actors in reach as ordered **candidates** (`InteractionCandidates::Score` = weighted camera
  distance + view angle) with a selection (`TInteractionSelection`: follows the first, `StepSelection` pins it to an
  actor, clamps at the ends). Names: `IPlayerInteractive::GetInteractionName` (container: `DisplayName`); a row reads
  `GetCandidateLabel` = action of `GetInteractionType` (OPEN / TRADE / PRESS / POWER / ENTER) + name.
  HUD list `UInteractionListWidget` (`BP_InteractionHint`, rows `UInteractionListRowWidget` = `BP_InteractionItem` +
  `BP_KeyHint`): a drum (`InteractionListLayout`, selected row fixed, translucent edges, rows slide), hidden while
  a screen is open (inventory, lobby station, pause menu: the controller's `IsScreenOpen`); key hint E / X by the last used device; the selected actor gets an outline
  (`InteractionHighlight`: custom depth stencil 1 → `M_PP_InteractionOutline` on the player camera, `r.CustomDepth=3`).
- **Inventory screen flow** (all in `ATypicalShooterPlayerController`, client-local UI):
  - `IA_ToggleInventory` (**Tab**) → `OpenInventory` / `CloseInventory`. Open = game+UI input mode
    with cursor; closed = game-only input (also applied in `BeginPlay`, which gives the viewport focus).
  - `IA_Interact` (**E**) → `PrimaryInteract`: the selected interaction candidate → `Interact`; for an
    `AItemsContainer` it opens the inventory *and* the container. While open, E transfers the displayed item between the grids (Tab closes); leaving
    interaction range closes only the container; closing the inventory closes the container too.
  - The screen is C++ (doc `Docs/Features/InventoryUI.md`): `UInventoryScreenWidget` (`BP_HUD.InventoryScreen`, no blueprint
    logic) shows itself by the controller's `GetInventoryOpenedChangedDelegate`; every `UPawnHudWidget` (combat HUD) hides
    meanwhile (also while a lobby station screen or the pause menu is open: `IsScreenOpen` / `GetScreenOpenChangedDelegate`). `SInventoryScreen` places the parts by `FInventoryScreenLayout` (pure geometry): player grid at full height,
    slanted panels in its corners = item info, character preview (`UCharacterPreviewComponent`, exists only while open),
    container (with Take all; only when one is open, via `GetOpenedItemsContainerChangedDelegate`, any `AItemsContainer`
    class), stats (`ICharacterStats_Model` → `SCharacterStatsPanel`), key hints (`InventoryKeyHints`).
    The player grid always shows `MaxGridRadius` (5) rings; those beyond `GridRadius` are locked until a capacity upgrade.
  - Esc can't be used for UI in PIE (it ends the session).
  - Gamepad / keyboard: Enhanced Input actions + contexts are hand-edited assets (`/Game/Input/Actions|Contexts/Common/Common/Common`;
    `GameInput` in `Input/GameInputDefinitions.h` knows only the contexts the code adds and the action names it binds, keys /
    slots / names / groups are read from the assets; simple actions are Player Mappable Keys, keyboard rebinding + save via `GameInputBindings`, F1 = key bindings screen
    `SKeyBindingsPanel` opened by the controller, attacks ignored while it is open),
    loaded by `CreateInventoryInput` / `UAttackInputComponent`: `GamepadIMC` (always, prio 0: View = toggle inventory, X = interact, D-pad up / down and mouse wheel
    = choose the interaction target while the inventory is closed) and `InventoryIMC` (added
    while the inventory is open, `InventoryIMCPriority` = 1, consumes keys): D-pad / left stick / arrows / WASD =
    cursor, A / Enter / click = confirm, B / right mouse = deselect or close, LB/RB = switch grid, X / E / double click =
    transfer the displayed item to the other grid, Y / F = take all, RT / Q = rotate it (`ServerRotateItem`), holding
    R3 / Delete = destroy it (its cell fills up red meanwhile; `RequestDestroyItem`, own inventory only). Keyboard Tab / E stay
    in the `IMC_Default` asset.
  - The cursor lives in `UInventoryUISubsystem` (`SetNavigableContainers` — grids left to right as on screen: the
    controller passes the opened container, then the pawn inventory; a left / right move past a grid edge enters the
    neighbouring grid; `MoveCursor` picks the hex neighbour best matching the direction and
    zig-zags vertically keeping a column; `SwitchCursorContainer`; `ConfirmAtCursor` selects / moves the
    selected item via `RequestTransferItem`). Mouse hover deactivates it; while active the info panel shows
    the item under it. Grids draw it via `UInventoryGridWidget::SyncSelection` → `SInventoryGrid::SetCursorCell`.
- **UI (MVP)**: Model interfaces (`IInventoryItem_Model`, `IItemsContainer_Model`, implemented by
  `UInventoryItem` / `UInventoryComponent`) → UObject presenters → view interfaces implemented by
  Slate widgets (`SInventoryGrid` on top of `SHhGridPanel`, `SInventoryGridItem`). UMG entry point:
  `UItemsContainer_Presenter::CreatePresenter(Model)` → `UInventoryGridWidget::AssignPresenter`, or
  `UInventoryGridWidget::bShowOwningPawnInventory` (follows the owning player's pawn).
  HUD (`BP_HUD`) is spawned by `BP_FirstPersonPlayerController`.
  - `SInventoryGrid` draws a background cell per grid cell (HUD style `T_UI_CellSeal` via `HudStyle::CellBrush`,
    colours `HudColors::ForGrid`) plus a round highlight fill (drop target > selected > cursor > hover), and handles all
    input itself: hover, click, drag & drop (`FInventoryItemDragDropOp`, payload = source presenter +
    slot). Cell under the cursor: `UHhGridFunctions::PointToHexAxialCoord`. Drops call
    `UItemsContainer_Presenter::HandleItemDropped` → source model `RequestTransferItem`.
  - Hover / selection are shared by all grids via `UInventoryUISubsystem` (local player subsystem):
    displayed item = selected, else the one pointed at last (cursor or mouse); every command acts on it (`GetDisplayedItem`).
    Items leaving a grid are forgotten. A click works like A: pick up, place, swap; on the selected item it deselects.
  - `UInventoryItemInfoWidget` (UMG wrapper of `SInventoryItemInfo`, an `IInventoryItem_View`) shows
    the displayed item's icon / name / description plus its power grid info (type, power, effect steps).
  - Power grid on screen (`UI/PowerGrid/PowerGridDisplay.h`, `UI/Slate/PowerGridOverlay.h`): the container presenter
    pushes `PowerGridDisplay::Build(grid)` into `SInventoryGrid::SetPowerGrid` on every grid change; the grid paints
    links, power / charge labels and slot marks over the items (`InventoryGridPowerPaint.cpp`) and pushes each cell's
    rotated faces into its `SInventoryGridItem`, which draws them as an underlay (spokes) under the centred icon
    (`InventoryGridUnderlay.cpp`); generated items also get a rarity-colored hex frame.
- Item content lives in `Content/Items` (blueprints, loot templates / modifiers / rarities / tables, icons), HUD widgets in `Content/UI/Widgets`.
- **Shooting** (`Public|Private/Shooting/`, doc `Docs/Features/Shooting.md`): primary / alternate attacks are
  server-only GAS abilities (`UAttackGameplayAbility`, slot = `EAttackSlot`) driven by
  attributes: `UAttackAttributeSet` (`Primary_*` / `Alternate_*`; only the weapon slot drives `Primary_*` for now, read via `GetAttribute(Slot, EAttackAttribute)` /
  `ReadStats`). There is no ammo reserve: a weapon receiver's stored charge is its magazine (a shot spends a round,
  see **Power sources**); an attack granted without a receiver item (enemies) has no magazine. A shot spawns one
  `AShotProjectile` per `FShotPattern` point from the muzzle (`IShotMuzzle`: the player's first person weapon socket where it is drawn on screen, the arms are posed on the server too; else the `Muzzle`-tagged component) towards the camera aim point;
  projectiles pierce (`UShotProjectileMovementComponent::HandleBlockingHit`) losing damage per hit. Damage goes
  through `IShotDamageReceiver` components (`UGasDamageReceiverComponent` → `UShotDamageEffect` SetByCaller per
  `Damage.Type.*` → `UHealthAttributeSet`; `USimpleDamageReceiverComponent` for plain durability). The character
  gets its attacks only from power grid receivers (`UReceiverAbilitiesComponent`; the receiver's `BaseStats` become
  the slot attributes' base values) and places `StartingItems` (edited in `BP_FirstPersonCharacter`, no C++ default: pain converter + rifle in the weapon slot
  + grenade + shield + spare shotgun) at
  BeginPlay, paid for (`UReceiverChargeComponent::CompleteReloadsNow`, then `PowerSourceCharge::FillSources`: the pain converter starts 4/4); input is generated in `UAttackInputComponent`
  (LMB / RT weapon, RMB / LT grenade, Q / LB shield → ability InputIDs, R / B reload; ignored while the inventory is open).
  Items change attacks only through the power grid (threshold effects, receiver ability pattern). `ATargetDummy` is a refilling GAS target;
  `UAmmoCounterWidget` (in `BP_HUD`, name kept) shows the power sources and the weapon / grenade / shield rows.
- **Movement** (`Public|Private/Movement/`): the ground jump is `UJumpGameplayAbility` (LocalPredicted, only when
  `CanJump()`), granted as `EAttackInputID::Jump`; `JumpAction` goes through the ASC. `UMovementAttributeSet`
  (`JumpVelocity`, `AirControl`) is mirrored into `CharacterMovement` by `UMovementAttributesComponent` (server seeds
  it from the movement component's configured values).
- **Power grid** (`Public|Private/PowerGrid/`, doc `Docs/Features/ItemPowerGrid.md`, in progress): items with
  `FPowerGrid_ItemFragment` (source / receiver / connector, open hex faces, rotated by `UInventoryItem::Rotation`)
  form a grid solved by `PowerGridSolver::Solve`; `UPowerGridComponent` (character and containers) re-solves on
  every layout event. Receiver slots: `ReceiverSlots` (weapon (0,-1) / grenade (-1,1) / shield (1,0)); a receiver works
  only in the slot of its `FPowerReceiverParams::Type` (feature in progress: `Docs/Features/ReceiverAbilities.md`).
  Item threshold effects: `FPowerEffects_ItemFragment` (steps: `Threshold`, `CharacterEffect` GE, `StatBonuses` =
  `FCharacterStatBonus` {`ECharacterStat`, value}) applied by `UPowerEffectsComponent` (server) — character GEs for
  reached steps, stat bonuses of all reached steps summed into one `UStatBonusEffect` (SetByCaller per stat) on
  `UCharacterStatsAttributeSet` (`Stats/`; formulas in `CharacterStats.h`). Receivers / connectivity play no part.
- **Power sources** (`Public|Private/PowerGrid/`, doc `Docs/Features/PowerSources.md`): `UInventoryItem::Charge`
  (replicated, carried by `CloneFor`, changes fire `GetItemStateChangedDelegate()` and the grid re-solves) = a source's
  charges (`FPowerSourceParams::Capacity`, 0 = endless; works while > 0; new = full), a battery's charged flag, a
  receiver's stored charge (weapon: rounds, `MagazineSize`). Refill (`UPowerSourceRefillComponent`, server, refills
  replicated): an emptied source takes its resource (`PowerSourceResource`: % of max health / charged batteries / souls,
  `FPowerResource_ItemFragment`), is off for `RefillTime`, comes back full; lacking it, it waits. Receivers
  (`UReceiverChargeComponent`, server): an uncharged receiver working in its slot, not cooling down, charges and every
  feeding source pays 1 (`PowerSourceCharge::SpendForUse`); a weapon loads over `ReloadTime` (the weapon slot cooldown);
  `UPowerGridComponent::GetUsableReceiver` = powered **or** charged → ability. Grenade series / shield raise spend the
  stored charge (after `EndAbility`). HUD: `UPowerSourcesStatusComponent` → `SPowerSourceList`; slot rows in
  `SReceiverSlotBars` (AMMO "8/12" / RELOAD / NO POWER). Items the game hands out itself (battery, soul, junk) are
  `UItemDefinition` assets `DA_Item_*` found through `UGameItemSettings` (Project Settings → Game → Game Items, `GameItems::Make*`).
- **Receiver abilities** (doc `Docs/Features/ReceiverAbilities.md`, code ready, assets not re-authored): the three
  slots are weapon / grenade / shield; `UCharacterStatsAttributeSet` (`Stats/`, percent stats + armor points, formulas
  in `CharacterStats.h`) is fed by item `StatBonuses`. Weapon = `UAttackGameplayAbility` reading `WeaponStats::Read`
  (base x Weapon Damage / Fire Rate, per-projectile crit, spread `FWeaponSpread` + client aim kick
  `UWeaponKickComponent`). Grenade (`Grenade/`): `UGrenadeGameplayAbility` throws `AGrenadeProjectile` with a
  `FGrenadeSnapshot`, explosion behavior `FRadialDamageExplosion`. Shield (`Shield/`): `UShieldGameplayAbility` raises
  `UShieldComponent` (block behavior), `IncomingDamage::Mitigate` = shield then armor. Slot cooldowns:
  `UReceiverCooldownsComponent`. Curses (`Curses/ReceiverCurse.h`): `FKnockbackCurse`, `FStickyCurse` on
  `FPowerReceiverParams::Curse`, passed to projectiles / grenade snapshots / shields.
- **Loot generation** (`Public|Private/Loot/`, doc `Docs/Features/LootGeneration.md`): data assets `ULootItemTemplate`
  (fixed power type, weighted face shapes + random rotation applied to the mask, `FLootIntRange`/`FLootFloatRange`
  numbers, modifier pool, name / description format / icon per rarity), `ULootModifier` (one threshold step: tier,
  `Loot.Modifier.*` tag), `ULootRarity` (name, color, slots `{Tier, Tag}`: exact tier, matching tag), `ULootTable`
  (count, weighted templates, rarity weights by level). `LootGenerator::Generate(Template, {Level, Seed, Rarity})` →
  plain `FInventoryItemManifest` + `FLootOrigin_ItemFragment`; all randomness from `FRandomStream(Seed)`; level 1–100,
  scaling ranges use the `ULootSettings` curve (Project Settings → Game → Loot). `AItemsContainer` `LootTable` /
  `LootLevel` / `LootSeed` (0 = random) adds rolled items after its hand-made manifest. Threshold step GEs apply with
  `FPowerThresholdEffect::CharacterEffectLevel` (loot: the item level). Test content in `Content/Items/<LootTemplates|LootModifiers|Rarities|LootTables>`.
- **Health**: `UHealthComponent` (`Shooting/HealthComponent.h`) on the player (`bRefillWhenDepleted`: immortal outside a run; in a run `UPlayerLifeComponent` makes the player mortal)
  and on enemies: sets `UHealthAttributeSet` health at BeginPlay, fires `GetDepletedDelegate()` once per depletion.
  `BP_HUD.HealthCounter` (`UHealthCounterWidget`) shows it.
- **Enemies** (`Public|Private/Enemies/`, doc `Docs/Features/Enemies.md`): `AEnemyCharacter` (ASC, health, the same
  `UAttackGameplayAbility` with weaker `AttackStats`, `SetFiring` / `CanShootAt` = range + Visibility line from the
  muzzle; its capsule blocks Visibility; dies at zero health) possessed by `AEnemyAIController`
  (`UStateTreeAIComponent` running `Behavior`; steps `UpdateTarget` / `UpdateFire` / `UpdatePosition`). StateTree tasks
  (`EnemyStateTreeTasks.h`) are thin wrappers; `ST_Enemy` is edited by hand in the StateTree editor (MCP can't
  edit StateTrees; `Enemies.Behavior.TreeCompiles` checks its states). Stand points: `EnemyPositioning`
  (distance band, jitter, sector, navmesh-reachable with room for the capsule; `NextArcWaypoint` = go around the target
  along the band instead of through it). Enemies use RVO avoidance. `AEnemyWaveSpawner` spawns waves (next after the
  whole wave died, list loops; random points only where the capsule fits); cvar `TypicalShooter.Enemies.Waves 0`
  disables them — PIE tests not about enemies use `Tests/EnemyWavesTestGuard.h`. Navmesh is generated at runtime
  (`RuntimeGeneration=Dynamic` in `DefaultEngine.ini`).
- **Enemy coordination** (`Public|Private/Enemies/Coordination/`, doc `Docs/Features/EnemyCoordination.md`):
  `UEnemyDirectorSubsystem` (tickable, server) groups live enemies by target (nearest player pawn) and runs one
  `FEnemyGroupCoordinator` per group: roles `EEnemyRole` Pressure / Flank / Cover (`EnemyRoles::Assign`: weighted quotas,
  `AEnemyCharacter::AllowedRoles`, stable), sectors around the target (`EnemySectors::Assign`; flankers outside the target's
  view), attack tokens (`FEnemyTokenPool`: count from group size, hold time, cooldown, rarer out of the target's view).
  Recomputed on register / death / target change and every `UpdateInterval`. The controller fires only with a token
  (`CanAttack` — melee / kamikaze types override it) and stands by role band (`RoleBandOverrides` per class) and sector
  (`EnemyRoleStand::Apply`). `ST_Enemy`: Combat → Pressure / Flank / Cover / Free states (`Enemy: Has Role`). All tuning in
  Project Settings → Game → Enemy Coordination (`UEnemyCoordinationSettings`); debug draw:
  `TypicalShooter.Enemies.Debug.Coordination 1`.
- **Enemy tactics and types** (`Public|Private/Enemies/Tactics|Cover|WeakSpots|Types/`, doc `Docs/Features/EnemyTactics.md`):
  hold a stand point until a reason (`EnemyReposition`), stagger, retreat when wounded, cover spots from `ALevelCover`
  (hide / peek), weak spots (`UEnemyWeakSpotComponent`, head / core, hit marker). Types derive `AEnemyCharacter` and override
  `UpdateAttack` / `CanAttack` / `StopAttack` / `IsAttackLocked`; telegraphed attacks go through the replicated
  `UEnemyTelegraphComponent`: `AEnemyCyberDog` (lunge bite; skinned mesh `Characters/Prototypes/kobo_shiba_inu` animated by
  the graph-less `UClipBlendAnimInstance` via `CyberDogAnimation::Pick`, accent lights on bones `FEnemyLookPart::Bone`, death
  clip instead of a ragdoll — the imported physics asset is unusable), `AEnemyImpDrone` (stealth → flying → dash + blast),
  `AEnemyCaster` (burning floor mark `AEnemyHazardZone`), `AEnemyHacker` (channel beam, disables a receiver slot),
  `AEnemyBuffer` (link halving an ally's damage), `AEnemySummoner` (ritual, minions counted by the wave). Grey box looks:
  `UEnemyLookComponent` + `EnemyLooks::*` (primitive parts, accent colour per type; BP_Enemy's mannequin tinted).
  Content: `BP_Enemy_<Type>`, arena pools, `Lvl_FirstPerson` waves 4-7 (hand-edited; type paths for tests in `Tests/EnemyTypesTestContent.h`).

- **Settings and content values** (doc `Docs/Features/NoConstantsInCode.md`): code holds no values. Project-wide ones are the pages
  `U*Settings` under Project Settings → Game (list in `Docs/Technical/Tools.md`), neutral in C++, every field written in
  `DefaultGame.ini` (`CodeStructure.Settings.ValuesInIni`), read by `UX::Get()`; UI texts = a `UENUM` key → `FText` map, distances
  `HudStyle::Space(EHudSpace)` / `EditorLook::Padding(EEditorSpace)`. Weapons are blueprints in `/Game/Weapons/Blueprints`
  (`BP_ShotProjectile`, `BP_GrenadeProjectile`, `GA_PrimaryAttack` / `GA_ShotgunAttack` / `GA_ThrowGrenade`, `BP_TargetDummy`), enemies keep
  their numbers in `BP_Enemy*` (`BP_EnemyHazardZone` = the burning circle), camera limits in `BP_PlayerCameraManager`, lobby objects in
  `BP_LobbyStation` / `BP_LobbyRunLift`. Doors, triggers, mechanisms, cover, offers, cabs and exits look and behave as their
  `BP_GreyRoom_*` / `BP_PuzzleTrigger_*` graphs say, through the API of the C++ class. A new enemy, encounter or layout asset is made as a
  copy of a filled one: an empty one is all zeros. Tests bring their own numbers: `Tests/TestEnemies.h`, `TestShooting.h`,
  `ReceiverTestParams.h`, `LevelParamsTestDefaults.h`.

- **Level generation** (`Public|Private/LevelGen/`, doc `Docs/Features/LevelGeneration.md`, archived): the stage 1 hex
  tile generator (`ALevelBuilder`, `Lvl_Generated`) was removed; level rooms + the run replace it. Shared pieces left in
  `LevelGen/`: `ALevelExit` (sign, hologram), `FLevelParams` / `FLevelBuildInfo`, `ULevelBiome`, `FLevelGeometry`
  (cell → world), `LevelSeeds` (`MakeLevelSeed(run seed, level, exit)`, `MakeContainerSeed`), `ULevelGenSettings`;
  the grey tiles (`BP_GreyRoom_*`: cores, point tiles, floors, grates, walls, railings, ramps, chamfers, laser props) are put together in
  their blueprints, code makes no meshes for them. Tests
  `TypicalShooter.LevelGen.*` (exit sign / hologram, seeds, grey box pieces).
- **Level rooms** (`Public|Private/LevelGen/Rooms/`, doc `Docs/Features/LevelRooms.md`, replaces stage 2 of level
  generation): a level is a plan of **blocks** (rooms of `ELevelRoomKind` + corridor chains) on cells `FLevelCell`
  (hex + layer, 3 layers) joined by doors (`FLevelDoor`, `ELevelDoorState`: open / auto / mechanism / broken / arena /
  secret / elevator; stairs = vertical corridor↔corridor doors). `LevelRooms::Generate(Params, Seed, MaxAttempts)` is pure:
  `BuildPlan` grows zones from the entrance with big arenas between them (articulation points of the free graph), small
  arenas as dead ends, then `PlaceArenaRewards` (reward cells, independent bonuses: upgraded reward / reward room (`ELevelRoomKind::RewardRoom`) / bonus
  elevator, each with an arena puzzle) — everything working first (`BuildWorkingLevel`: rewards, loops, open bypasses, `MainRoute`), then `Complicate` (`PlacePower`: sources of power on the branches, `AddBrokenDoors` last).
  `ALevelRoomsBuilder` (map `Lvl_Rooms`, biome part `ULevelBiome::Rooms`, params `FLevelParams::Rooms`) spawns
  `LevelRoomPieces::Collect` pieces (clients too, from the replicated `FLevelBuildInfo`) and on the server `ALevelDoor`s,
  `ALevelMechanism`s (an `AItemsContainer` powered by a soul or a battery), `ALevelArena`s (entering calls the fight; any fight, follow-ups and bosses too, starts only with
  all players inside — `StartFightWithAll`; until then doors with nobody behind are sealed — then locks the doors and
  plays waves from its room style's `ULevelEncounter`; cleared = unlock, base / reward room rewards with `AItemsContainer::LootRarity`),
  `ALevelBonusElevator`s (powered: the cab brings the boss → a player at the door + all players in the arena → it opens, boss fight, door held open → reward + exit, door as usual) and `ALevelExit`s (main exit open from the start);
  an exit rebuilds in place. Grey box content is hand-edited. Tests
  `TypicalShooter.LevelRooms.*` (pure / bare world) and `LevelRooms.Flow` (PIE).
- **Arena puzzles** (`Public|Private/LevelGen/Rooms/Puzzles/`, doc `Docs/Features/ArenaPuzzles.md`): every reward above an
  arena's base one (upgraded reward / reward room / bonus elevator) is opened by a puzzle (`FLevelArenaPuzzle`: kind
  `EArenaPuzzleKind`, trigger count, time limit, follow-up wave / boss — rolled by `ArenaPuzzles::Roll` from
  `FLevelRoomsParams::Puzzles`; its effort for the reward's rarity = the hardest trigger's `Effort` + extras, `ArenaPuzzles::GetEffort`, `FLevelRoomsParams::PuzzleEfforts`).
  Triggers go to puzzle slots (`ULevelSlotComponent`) of any placed tile, cover or core of the block (the builder's
  `PlanPuzzleSlots` + pure `PuzzleSlotPlanner` — doc `PuzzleSlots.md`): `AArenaTargetTrigger` (any hit),
  `AArenaDestructibleTrigger` (durability; look variants `FArenaDestructibleVariant` from the arena style,
  replicated), `AArenaButtonTrigger` (E), or `ALevelMechanism`s with a soul; they look like
  the arena's decor (`SetTint`, slot objects of the block's set). Mechanisms stand only in slots too
  (`PlaceDoorMechanisms`: doors, cores, tiles; no slot = the bypass stays open).
  Corridors have slots in chamfer niches (`ALevelChamferNiche`, a `Chamfer` tile variant put together in its blueprint); walls and floors have none. `AArenaPuzzle` (server, replicated
  progress) is active after the arena is cleared; a timer starts with the first counted trigger, a timeout resets all;
  a follow-up fight runs in the arena; the power lamps of what it opens
  (`ULevelPowerLampsComponent`: door, reward point tile, mechanism) show the progress, a counted trigger fires a laser at its lamp. Solved →
  its state component powers what it opens (reward point / reward room wall / bonus elevator, doc `TileStates.md`). Tests `TypicalShooter.ArenaPuzzles.*`, PIE `ArenaPuzzles.Flow`.
- **Level structures** (`LevelGen/Rooms/`, `Shop/`, doc `Docs/Features/LevelStructures.md`): the rooms layout gains steps
  after the doors — `PlaceShop` (one `ELevelRoomKind::Shop` dead end off a corridor), `RaiseTallRooms` (big arenas two
  layers high; zones are corridors only, no normal rooms since BiomeSettings R10: `FLevelBlock::Air`, `GetAirBlockAt`; corridors over them are bridges), `FindOverlooks` (railing
  faces of rooms / corridors towards a tall room's air of the same or an earlier zone, so the jump down skips no big
  arena), `PlaceGrates` (`Grates`: floors between two blocks); cover is placed by the builder last (see Tile occupancy). Pieces: corridor chamfers (elongated corridors), air walls,
  `Railing`, `Grate`. World actors are C++ grey boxes by default (`ALevelCover` destructible via
  `USimpleDamageReceiverComponent`); railings / grates are Wall / Floor tiles in an `ELevelTileVariant`
  (`Overlook` / `Grate`, in `FLevelTilePrefabContext`) that the prefab adapts to (it shows the parts of the variant's `ULevelTileVariantComponent` group; a grate lets
  Visibility / Camera / Projectile pass).
  Shop: junk items (`FJunk_ItemFragment`, `EJunkKind` Scrap / Sulfur / Gossip, `ULootTable::JunkCount`), prices
  `TArray<FJunkAmount>` (`JunkPrice::PickPayment` = exactly the price, `ShopPrices::Roll`), `ALevelShopOffer`
  (an `AItemsContainer`: junk on the full price inside → replaced by its goods once), stocked by
  `ULevelShopStyle` (an item from the biome `LootTable`, batteries, a soul). Tests `TypicalShooter.Shop.*`, `LevelRooms.*`, PIE `LevelStructures.Flow`.
- **Tile occupancy** (`LevelGen/Rooms/`, doc `Docs/Features/TileOccupancy.md`): one tile per cell. `FLevelCellOccupancy`
  (cell → tile role) is claimed in order structure (ramps / stairs) → cores → reward points → spawn points (count from the
  arena style: 2 small / 4 big) → cover (`PlaceCover`, called by the builder). Mechanisms / puzzle triggers are slot
  objects and take no cell. Cover (`ELevelCoverKind`) stands inside its cell: slab = wall through the centre vertex to
  vertex, corner = two walls from the centre to two corners (120°), pillar (hexagonal, drawn to cover beside it); a cover
  is kept only if the arena stays walkable by cell parts (`LevelRooms::IsArenaWalkable`).
- **Level tiles** (`Public|Private/LevelGen/Tiles/`, `LevelGen/Rooms/LevelPieceSpawner*`, doc `Docs/Features/LevelTiles.md`):
  every static piece of the rooms has a tile role `ELevelTileRole` (15 roles, the last one `Structure` = a multi-tile `ULevelStructureTile`, doc `CoreEditor.md`; doors / cabs / exits / cover / shop offers need their actor class, `LevelTiles::GetPrefabClass`; railings / grates are Wall / Floor tiles in a place variant).
  `ULevelTile` = role + prefab; puzzle triggers / mechanisms are no tiles but `ULevelSlotObject`s (`ELevelSlotKind` + prefab, `ULevelTileSet::SlotObjects`) standing in `ULevelSlotComponent` slots; `ULevelTileSet` groups weighted entries by role (`Roles`, `AddTile`); each room style has
  its own set; `LevelTiles::Pick` (weighted, seed = level seed + piece index: same on clients). Looks: the biome's
  `ULevelTheme` (`ThemeMaterial` + `FLevelThemeColors` into `Theme.*`, sky, lamps) and per-role
  `MaterialOverrides` of the room style (`LevelRoomStyles::GetMaterial`).
  `FLevelPieceSpawner` spawns + themes pieces for `ALevelRoomsBuilder` and the previews. Validation: `LevelTileEnvelope`
  (role bounds), `LevelTileValidation::Check / CheckSet / CheckStyle` (a style lacking a tile of a role its rooms use is an
  error; such pieces are left out with a warning) / `CheckBiome` (`IsDataValid` on the assets, commandlet
  `-run=ValidateLevelTiles`, exit 1 on errors). Editor-only previews: `ALevelTilePreview` (prefab on a hex cell, lines,
  envelope box, Validate / Next Variant), `ALevelStylePreview` (mini layout `LevelStylePreviewLayout`, transient pieces);
  map `Lvl_TileWorkshop`. Grey tiles / set / styles in `/Game/Levels/<Type>/Common/Common/Common`. Tests `TypicalShooter.LevelTiles.*` (`WorkshopFlow` in the editor).
  Asset editor windows (module `TypicalShooterEditor`, `LevelTileEditor/`): double-click a tile / set / theme →
  `FLevelTileEditorToolkit` subclasses (Viewport on `FLevelTileEditorScene` = `FPreviewScene` with the preview actors,
  Details, Issues; rebuilt on `OnObjectPropertyChanged` / undo), registered by `UAssetDefinition_LevelTile*`; tile editor
  toolbar: room kind, layers, Create Prefab (`LevelTilePrefabs`, parent from `ULevelGenSettings::TemplateTileSet`); set
  editor: tile list with weights / chances + Next Variant; theme editor: mini layout of the template set. Tests `TypicalShooter.LevelTileEditor.*`.
- **Tile states and power** (`LevelGen/States/`, doc `Docs/Features/TileStates.md`): every interactive level object has a replicated
  `ULevelStateComponent` with a derived state Broken / Sealed (a fight) / AwaitingPower / Ready and the separate flag `IsPowering`;
  sources (mechanism, trigger, puzzle, cleared arena, elevator) are linked with `AddSource`, a target needs all of them.
  Prefabs declare `SupportedStates` and `Effort` (read by `TileStates::Describe`; tile picks respect them, `TileStateNeeds`).
  Reward rarity = the efforts on the easiest way (`LevelRewardRarity`). Generator steps over the working level: `PlacePower` →
  `RemoveElements` → `UnpowerMechanisms` → `AddBrokenDoors`, shares in `FLevelRoomsParams::Power`; no slot = the complication is
  dropped. Lamps `ULevelPowerLampsComponent` show the sources, lasers `ALevelPowerBeam`. Tests `TypicalShooter.TileStates.*`, PIE
  `TileStates.Flow` (listen server + client).
- **State indicators** (`Public|Private/StateIndicators/`, doc `Docs/Features/StateIndicators.md`): a row of three lamp
  cubes `UStateIndicatorComponent` (not replicated; the owner sets it from its own replicated state on every machine)
  shows `EStateIndicator` Working (cyan) / Fight (red, blinking) / NoPower (gold, middle lamp) / Broken (crimson, outer
  lamps, glitching) / Hidden; pattern `StateIndicatorPattern`, colours from `HudStyle`, per-lamp MIDs of
  `MI_LevelTheme_Lit`, ticks only while animated. `StateIndicatorMapping` maps doors (both sides; open doorways, reward
  room walls and doors held open: none), exits, mechanisms, shop offers.
  Progress mode `SetProgress` (any number of lamps, own blink, gold) draws the arena puzzle lamps. Tests
  `TypicalShooter.StateIndicators.*`, PIE `StateIndicators.Flow` (listen server + client).
- **Game loop** (`Public|Private/GameLoop/`, `Meta/`, doc `Docs/Features/GameLoop.md`): `UGameLoopSettings` (Project
  Settings → Game → Game Loop: `LobbyMap` = `Lvl_Lobby`, `RunMap` = `Lvl_Rooms`, `RunEndDelay`); `GameLoopRules::IsLobby`
  (world = `LobbyMap`): no starting items, inventory or waves there, no held weapon model,
  first person arms or combat HUD (`ShowsHeldWeapon` / `ShowsFirstPersonArms` / `ShowsCombatHud`). Lobby: `ALobbyStation` (kind → TRADE / CUSTOMIZE / TALK /
  READ / REVIEW row, `ULobbyStationScreenComponent` on the controller shows `SStationScreen`), `ALobbyRunLift` (all players
  inside for `DepartDelay` → `ServerTravel` `RunMap?RunSeed=N`, `RunTravel`). Run: `ALevelRoomsBuilder` takes the seed from
  the travel options, the first biome by `RunLevels::PickFirstBiome`, calls `URunSession::BeginRun` (world subsystem: player
  lives `UPlayerLifeComponent` mortal, all dead → Lost, `CompleteRun` → Won; then `ServerTravel` to the lobby after
  `RunEndDelay`; without `LobbyMap` the run restarts in place — tests of that use `Tests/GameLoopNoLobbyScope.h`). Cvar
  `TypicalShooter.GameLoop.PlayersMortal 0` keeps players immortal (PIE tests with fights: `Tests/PlayerMortalityTestGuard.h`).
  Controller components: `URunSpectatorComponent` (the dead watch the living), `URunOutcomeNoticeComponent` (`SRunEndScreen`),
  `UPauseMenuComponent` (Esc, Shift+Esc in PIE / Menu → `SPauseMenu`: Resume / Key bindings / Clock out / Quit, `IMC_Dialog`;
  Clock out → `USurrenderComponent::ClockOut`). Meta progress: `UMetaProgressSubsystem` +
  `UMetaProgressSaveGame` (slot `MetaProgress`). The lobby map and `GameDefaultMap` are set by hand.
- **Run** (`Public|Private/Run/`, `LevelGen/Rooms/LevelRoomsBuilder*.cpp`, doc `Docs/Features/Run.md`): `URunDefinition`
  (`DA_Run_Default`: 6 `FRunLevel`s = weighted biomes + level 1-100 + `LayoutProfile`; `RunLevels::Validate / PickBiomes`). With
  `ALevelRoomsBuilder::Run` set the builder starts on the first run level, exits lead to different biomes of the next
  one (sign "Biome · N / 6"), the last level's exits complete the run (`OnRunCompleted`) and start a new one.
  `FLevelBuildInfo` replicates `RunLevelNumber` / `Level`; the level is the loot level and the enemy level.
  `UEnemyLevelSettings` (Project Settings → Game → Enemy Level, curves): enemy health / damage / spread / burst pause /
  speed, extra attack tokens by the group's highest level; `AEnemyCharacter::SetEnemyLevel` before BeginPlay (deferred
  spawn in `AEnemyWaveSpawner`). Biome data (doc `Docs/Features/BiomeSettings.md`): `ULevelBiome` =
  `DisplayName`, `Icon`, `LootTable`, `Theme` (`ULevelTheme`), `Rooms` (`FLevelBiomeRooms`: shop / elevator / corridor /
  reward room styles + weighted big / small arena style lists, picked per block deterministically on every machine).
  `ULevelRoomStyle` (+ `ULevelArenaStyle` / `ULevelShopStyle` / `ULevelElevatorStyle` / `ULevelCorridorStyle`) = tile
  set (its `Core` entries are the only cores its rooms take, `LevelRoomCores::GatherCandidates`), material overrides, `Height`
  (`ELevelRoomHeight`: the plan picks a big arena's style entry first and raises it as the style says, `BigArenaHeights`). Only arenas fight: `ULevelArenaStyle::Encounter` (`ULevelEncounter`: enemy
  pool + level wave budget, `LevelArenaWaves::Roll`) and a `SpawnPoint` tile are required; the boss is the elevator style's.
  Nothing stands in for a missing tile: the piece is left out with a warning, validation reports an error.
  A level's shape (`FLevelRoomsParams`: counts, sizes, chances, puzzles, rarity steps) is the asset `ULevelLayoutProfile`
  (`DA_Layout_Default`) of the run level, not of the biome; the builder's `Rooms` is only the current level's copy.
  Everything the generator places comes from the room style's tile set (`PickActorTile`); `ULevelGenSettings` keeps the cover share. Tests `TypicalShooter.Run.*`, PIE `Run.Flow`.
- **Run biomes** (`Public|Private/Run/`, doc `Docs/Features/RunBiomes.md`): `DA_Run_Default` = 12 biomes in 3 tiers + the
  finale Boardroom, 70 room styles, 6 run levels — assets once made from a catalogue (removed), filled by hand; tests check
  them through `Tests/RunContentTestFixture.h`. Placed by the content layout (`Docs/ContentLayout.md`): a style's assets (style, tile set, own tiles / slot objects,
  `BP_*` children of the grey prefabs; cores / structures stay shared grey) in `/Game/Levels/<Type>/<Tier>/<Biome|Common>/<Kind>_<Style>`,
  a biome's (biome, theme, `MI_<Biome>_Surface`) in `/Game/Levels/<Type>/<Tier>/<Biome>/Common`,
  `DA_Run_Default` + `Finale` (set on `Lvl_Rooms`' builder).
  Exit lifts take the destination biome's elevator style (`FLevelBuildInfo::ExitBiomes`, replicated); exits lead to
  unvisited biomes (`VisitedBiomes`, `RunLevels::PickUnvisited`), a bonus lift with none left is Broken; after the last
  level every exit leads to `URunDefinition::Finale` (`FLevelRoomsParams::bFinale`: entrance + one big arena, its fight =
  the lift style's boss `BP_Boss_Finale`; won → `CompleteRun`). Tests `TypicalShooter.RunBiomes.*`.
- **Locomotion** (`Public|Private/Animation/`, `Movement/`, doc `Docs/Features/Locomotion.md`, stage 1): body ABP
  `ABP_Humanoid_Base` (parent `UTSLocomotionAnimInstance`: `FLocomotionAnimState`, left hand two bone IK onto the held weapon's
  `GripPoint_002`) for the player and NPCs; first person arms `ABP_FP_Arms` (`UTSFirstPersonArmsAnimInstance`: bob / sway /
  sprint pose, weapon aim IK, posed on the server too). Shots leave the first person muzzle where it is drawn
  (`IShotMuzzle`, `FirstPersonWeaponAim::OnScreenMuzzle`). Sprint = GAS ability; actions / held weapon via
  `UCharacterActionAnimComponent` + `UCharacterAnimSet`; death ragdoll `UDeathRagdollComponent`.
- **HUD style** (`Public|Private/UI/Style/`, doc `Docs/Features/HudStyle.md`): one place for UI looks —
  `UHudStyleSettings` (Project Settings → Game → HUD Style: palette `EHudColor`, font roles `EHudFont` Tiny / Small / Body /
  Heading / Counter over the VT323 pixel font (no Cyrillic: Tiny5 is the choice for it), sizes = multiples of `FontGridSize`, frame / cell textures); code reads it via `HudStyle::Color / Font /
  FrameBrush / CellBrush` and state colours via `HudColors` (health, grid highlights, power steps, interaction rows).
  Font, textures, icons and widget looks are ordinary hand-edited assets (`SourceArt/` keeps only the sources: VT323 TTF +
  OFL, PNGs); an item's icon is set on the item itself. `UCrosshairWidget`
  (`SPixelCrosshair`) sits in `BP_HUD`; power grid links are drawn as PCB traces (`PowerGridTrace::Route`).
- **Combat HUD (MVP)** (`UI/CombatHud/`): counters are MVP like the inventory, no per-frame polling. UMG wrappers derive
  `UPawnHudWidget` (follows the owning player's pawn, `FindModel` = component implementing the model interface) and push
  through a presenter into a Slate view: health (`IHealth_Model` = `UHealthComponent` → `SHealthCounter`), power
  sources (`IPowerSources_Model` = `UPowerSourcesStatusComponent` → `SPowerSourceList`, a refill bar advances by
  `FillRate` itself), weapon / grenade / shield rows (`IReceiverSlots_Model` = `UReceiverSlotsStatusComponent`, fed by
  power grid / cooldown / shield events + a cooldown-end timer → `SReceiverSlotBars`, which advances a cooldown fill by
  `FillRate` itself). Gotcha: an automation test named like a group (`X` next to `X.Y`) is hidden — use leaf names.
- Client input to server-only abilities: GAS never sends the release of an ability inactive on the client;
  `UAttackInputComponent::HandleReleased` sends `ServerSetInputReleased` itself (`Shooting.ClientFire`).

- **Balance lab** (module `TypicalShooterEditor`, `BalanceLab/`, doc `Docs/Features/BalanceLab.md`): Tools → Typical Shooter →
  Balance Lab (console `TypicalShooter.BalanceLab`) predicts fights from the real assets with the game's own formulas: a
  hypothetical encounter against a setup, where its damage crosses the player's health = the setup's limit; choice of axis /
  measure, kill table of every enemy, random setups and their spread, CSV into `Saved/BalanceLab`. Pure calculation
  (`BalanceSetup`, `BalanceKill`, `BalanceSurvival`, `BalanceEncounters`, `BalanceCurves`, `BalanceRandomizer`) → `FBalanceLabModel`
  (no Slate) → `SBalanceLabWindow`. Setups = `UBalancePreset` assets `/Game/Balance/Presets/…/DA_Preset_*`. A changed attack
  cycle, shield, grenade or power rule of the game must be changed there too (tests compare them with real actors). Tests
  `TypicalShooter.BalanceLab.*`.

## Current state (as of 2026-12-23)

No constants in code (`Docs/Features/NoConstantsInCode.md`, branch `feature/no-constants-in-code`): all steps are done except trying
the door API by hand (12d, the user's).

Content generators are gone (`Docs/Features/RemoveGenerators.md`, merged into `main`): every asset is edited by hand, tests
check rules of the assets, input keys and the items the game hands out come from assets, PIE tests play on `Lvl_TestSandbox`.

C++ and all project blueprints compile. In PIE (standalone, server) both level containers fill
their inventories (`LogTypicalShooter: ... placed N of N manifest items`). The inventory screen has
been seen on screen (player grid, container grid, info panel, selection highlight). Multiplayer
replication (client → server RPCs over a real connection) is untested.

The inventory screen is assembled in C++ (`UInventoryScreenWidget`, see "Inventory screen flow"). `TypicalShooter.Inventory.ScreenFlow`
saves `InventoryScreen_*.png` in a rendering editor, also the screen alone at full HD (`*_1080.png`).

The two level containers hold test items (`Test Medkit/Ammo/Grenade`, `Test Armor/Scope`) with
`FInfo_ItemFragment` (pixel icons `/Game/Items/Icons/Common/Common/Common`) plus a soul converter and souls; the
second one also holds power grid test items (an energy converter with batteries, `Straight` / `Bent Conduit`,
`Damage Amplifier` with threshold steps). PIE tests play on their own copy `Lvl_TestSandbox` (`Tests/TestMaps.h`). `TypicalShooter.PowerGrid.Flow` saves `Saved/Screenshots/WindowsEditor/PowerGridFlow.png` when
run in a rendering editor (visual check of the power grid overlay and info panel).

Inventory screen (Tab) and container opening (E) are wired and covered by the automation test
`TypicalShooter.Inventory.UIFlow` (`Source/TypicalShooter/Private/Tests/InventoryUIFlowTest.cpp`): it
starts PIE itself, feeds keys through `UGameViewportClient::InputKey` (Enhanced Input mappings are
exercised; OS → Slate focus is not) and checks Tab open/close, E at a container (grid shows every
item), transfer container → player (player grid updates), Take / Take All, server rejection for a far
container, the gamepad flow (X opens the container, D-pad cursor drawn in the grid, A select + move into the
container without jumping, Q / RT rotation, RB, Y take all, B close, View toggle), W movement and jump. Gamepad keys go
through the same `InputKey` path. Real mouse drag & drop is covered only below the Slate event layer
(`UI.DragDrop*` call `MakeDragPayload` / `DropPayload` directly). Run via MCP: `AutomationTestToolset.DiscoverTests` →
`RunTests ["TypicalShooter.Inventory.UIFlow"]` → `GetTestResults` (the automation worker ends any
running PIE first). OS-level synthetic input (SendKeys / keybd_event) does not reach the editor's
game viewport — don't use it for testing. Logs: `LogTypicalShooter: Opened/Closed inventory|items container`; input setup
logs at Verbose. Before this, game input was effectively dead in PIE (the always-visible inventory
panel covered the screen and nothing set an input mode).

The HUD lists the interaction targets in reach (`BP_InteractionHint`, left side): wheel / D-pad choose, E opens the
chosen container, the chosen one is outlined; covered by `TypicalShooter.Interaction.Flow` / `ListWidget` / `ListScroll`
(PIE). Gotcha: a widget placed inside another widget blueprint keeps its own property values — changing the class
defaults (e.g. `BP_InteractionHint.RowClass`) does not reach the instance in `BP_HUD`; set it on the instance.

Open work:
- Multi-cell items (`FGrid_ItemFragment::Size` is ignored: one item per cell), stacking (`GetItemCount` is 1).
- Dropping items into the world.
- Gameplay effects of item adjacency on top of the layout event (design not started).
- On-screen button prompts for the input assets; gamepad rebinding.
- Multiplayer check of transfers and of the client-side layout event (dedicated server / client PIE).
- Shooting: hitscan / collider attacks, on-hit effects, resistances, power grid items in the level containers,
  projectile visuals, multiplayer check (see `Docs/Features/Shooting.md`).

Shooting works in PIE: the player fires at three `ATargetDummy` on `Lvl_FirstPerson` (LMB rifle; the shotgun is a spare
weapon receiver; R / B reloads), throws grenades (RMB / LT) and raises the shield (Q / LB); `BP_HUD.AmmoCounter` shows
the power sources (charges, refill, what they lack) and the magazine / grenade / shield state; covered by
`TypicalShooter.Shooting.Flow`. Power comes from charged sources (`Docs/Features/PowerSources.md`): the starting pain
converter refills from health (never killing), the energy / soul converters from batteries / souls in the inventory.

Verify blueprints headlessly with:
`UnrealEditor-Cmd.exe <uproject> -run=CompileAllBlueprints -unattended -nopause -NullRHI -stdout`

Enemies work in PIE: `EnemyWaveSpawner_Back` on `Lvl_FirstPerson` sends waves of `BP_Enemy` (2 / 3 / 4) that are
coordinated as a group: roles 2 : 1 : 1, spread around the player (flanker out of his view, going around along an arc),
at most `GetTokenCount(N)` firing at once; covered by `TypicalShooter.Enemies.Flow` and
`TypicalShooter.Enemies.Coordination.Flow`. Waves 4-7 bring the six enemy types (dog, imp drone, caster, hacker, buffer,
summoner) with shooters; enemies use cover and have weak spots; the client sees the types' signs
(`TypicalShooter.Enemies.Types.Flow`, listen server); `Enemies.Types.LineupFlow` saves `EnemyTypesFlow_Lineup.png` /
`_LineupGrey.png` in a rendering editor. The template NPC AI was removed; unused template content is listed in
`Docs/ContentCleanup.md`.

Locomotion stage 1 is merged (sprint, first person arms with weapon aim IK, humanoid body / NPC ABP, death ragdoll);
networked PIE tests (`Shooting.MuzzleFlow`, `Shooting.ClientFire`) switch the play settings to a listen server with a client
(`Tests/NetPIETestSettings.h`) and restore them.

The HUD and inventory follow the art direction (`Docs/Features/HudStyle.md`): VT323 pixel font, palette (cyan player /
gold interactive / red danger), pixel frames, crosshair, seal cells, PCB power traces, pixel item icons;
`TypicalShooter.HudStyle.Flow` saves `Saved/Screenshots/WindowsEditor/HudStyleFlow_Combat.png` and
`HudStyleFlow_Inventory.png` in a rendering editor.

Level rooms (layered levels of rooms / corridors / doors, `Docs/Features/LevelRooms.md`) work in grey boxes on
`Lvl_Rooms` (merged into `main`): arenas, rewards, reward rooms, mechanism bypasses, bonus elevators with a boss
stub, rebuild through elevators; covered by `TypicalShooter.LevelRooms.Flow`. Rewards above the base one are opened by
arena puzzles (`Docs/Features/ArenaPuzzles.md`: grey box triggers disguised as decor, lamp rows; covered by
`TypicalShooter.ArenaPuzzles.Flow`, screenshots `ArenaPuzzlesFlow_Lamps.png` / `_Solved.png`). Level structures
(`Docs/Features/LevelStructures.md`, branch `feature/level-structures`): arena cover, a shop trading junk for an item /
batteries / a soul, tall rooms with balconies / bridges, grated floors, elongated corridors; covered by
`TypicalShooter.LevelStructures.Flow` (screenshots `LevelStructuresFlow_Shop.png` / `_Balcony.png` / `_Grate.png`).
Enemies use cover but do not jump down yet; same-layer terraces, hatches and a network check are open.
The run (`Docs/Features/Run.md`, `Docs/Features/RunBiomes.md`) plays on `Lvl_Rooms` (`DA_Run_Default`: 12 catalogue biomes
in 3 tiers, each room style with its own grey placeholder assets to fill by hand, then the Boardroom finale with a boss
stub): 6 levels at levels 1-50, stronger enemies and higher loot per level, coloured grey box themes; covered by `TypicalShooter.Run.Flow` (screenshots
`RunFlow_Entrance.png` / `RunFlow_Arena.png` in a rendering editor). Player death, a run summary screen and a network
check are open.

Level tiles (`Docs/Features/LevelTiles.md`, branch `feature/level-tiles`): rooms are built from tile assets by role
(`DA_TileSet_GreyRooms` + per-style sets with their own cores, themes `DA_Theme_*`), checked by Data Validation / `-run=ValidateLevelTiles`;
`Lvl_TileWorkshop` shows the tiles and themes (`TypicalShooter.LevelTiles.WorkshopFlow`, screenshots
`LevelTilesWorkshop_Style.png` / `_Tiles.png`); the assets open in their own editor windows
(`TypicalShooter.LevelTileEditor.Screenshots`: `LevelTileEditor_Tile.png` / `_Set.png` / `_Style.png`).

State indicators (`Docs/Features/StateIndicators.md`): doors, exits, mechanisms, shop offers and bonus elevators
show their state with a lamp row, the arena puzzles their progress with the same component; checked on a listen server
with a client by `TypicalShooter.StateIndicators.Flow` (screenshots `StateIndicatorsFlow_Mechanism.png` / `_Shop.png`).

Target level generation rules (`Docs/Features/LevelGenerationRules.md`, agreed 2026-12-13): stage A is merged —
3-layer entrance / exit elevator shafts with a seamless fake ride (the exit cab waits for all players, survives the rebuild),
arenas over two layers (mezzanine + ramp), fixed bonus counts (`BonusElevatorCount` 1-2, `RewardRoomCount` 2-3; reward
rooms also off corridors: the puzzle active at once, its
follow-up locks the block (`ALevelArena::bOnlyFollowUps`); no slots → destructible wall `ALevelDoor::MakeDestructible`),
a style for every room (`LevelRoomStyles`, see BiomeSettings). Stage B is merged into `main`: optional multi-cell room cores (`ULevelCoreTile`, grey ones
`BP_GreyRoom_Core_*` / `DA_Core_*`), spawn / reward point tiles (waves spawn only from tile spawn points,
rewards and shop offers stand on reward points: the room's event activates the point and it gives its container out, no point = no reward; a boss's reward is given out by the exit tile, which then opens), puzzles fitted to the
block's slots after the tiles (any tile, cover, core; no slots → destructible wall or no bonus reward), reward
rarity = sum of steps on the easiest way from the entrance (`LevelRewardRarity`).

Tile states and power (`Docs/Features/TileStates.md`, merged into `main`): doors, mechanisms, puzzles, exits and offers share
states and power links; levels are generated working, then complicated off the main route; every arena fight waits for all
players. Repairing broken objects, a hint that a fight waits for players and a check with two real players are open.

Biome settings (`Docs/Features/BiomeSettings.md`, merged into `main`): a biome = name, icon (on the exit
sign), loot table, theme asset (material, colours, sky, lamp lights) and room styles (tile set with its cores,
material overrides, height, encounter); no normal rooms, the big arenas' height comes from their style.

The slums pieces (`Docs/Features/SlumsBiome.md`, archived): their generator, workshop, set and cores were removed
2026-12-21; left are the 10 prefabs `BP_Slums_*` (`/Game/Levels/Prefabs/Common/Common/Common`) (grey box actors dressed with `PA_UrbanCity`
meshes, tag `LevelTheme.Keep` keeps their materials), parents of the run's Slums corridor style
prefabs — edited by hand now. Only the used part of the pack is in git (textures downsized to 1K); add new dependencies with
`SourceArt/PackSubset/` (`pack_closure.py ThirdParty/PA_UrbanCity` → `shrink_textures.py` → `git add --pathspec-from-file`), never the whole pack.

Tile occupancy (`Docs/Features/TileOccupancy.md`, merged into `main`): level tiles never share a cell (audited by
`TypicalShooter.TileOccupancy.NoOverlap`); cover is full height, in-cell walls joining at the cell corners. Open: cover
density (~12% of arena cells), room for spawn points next to a core, rewards without a free cell.

Core editor and structures (`Docs/Features/CoreEditor.md`, done): a core's cells have roles
(Solid / Cover / Walkable / Free / SpawnPoint / RewardPoint) painted in its editor window (Cells tab: hex grid, slot marks,
rotation; overlay in the viewport); `ULevelStructureTile` = a rigid template of parts on cells, placed by the builder in
arenas / corridors after the cores (`LevelRoomStructures`); grey example `DA_Structure_LaserProps` (emitter + catcher props).
The laser's behaviour (hazard / puzzle / power) is deferred.

The game loop (`Docs/Features/GameLoop.md`, merged into `main`): the game starts in `Lvl_Lobby` (grey box, stations
with "coming soon" screens, meta shop with the saved meta currency (BENEFITS POINTS), contracts board; empty hands, no combat HUD), the run lift takes all players to
`Lvl_Rooms` with a new run seed (first level = a tier-1 biome), players are mortal in a run (spectate the living, clock out from
the Esc / Menu pause menu), the run's outcome (all down = contract terms extended, finale won = contract terms amended) brings everyone
back to the lobby; covered by `TypicalShooter.GameLoop.Flow` and `.NetFlow` (listen server + client). Purchases, meta
currency rewards, customization, NPCs, documents, real contracts and limited respawns are open.
