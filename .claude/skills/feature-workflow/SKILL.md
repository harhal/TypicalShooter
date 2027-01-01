---
name: feature-workflow
description: Develop a TypicalShooter feature on its own branch in small, reviewable iterations - describe the feature and its requirements first, create a feature branch, implement it in small test-first commits split into small code units, keep the requirements updated as they change, and merge into main when done. Use when the user starts, continues or finishes work on a feature ("new feature", "start feature X", "next iteration", "finish/merge the feature"), or types /feature-workflow.
argument-hint: "[start <feature> | next | status | finish]"
---

# Feature workflow

One feature = one branch = one living doc in `Docs/Features/`. Work moves in small iterations;
each iteration is one focused commit that builds and passes the tests. Talk to the user in Russian;
code, identifiers, branch names and commit messages in English (see CLAUDE.md).

Pick the phase from the argument or from the state: on `main` with no feature in progress → **Start**;
on a `feature/*` branch → **Iterate** (or **Finish** when the plan is done / the user asks).
`status` → summarise the feature doc's plan (done / next / open questions) and `git log main..HEAD --oneline`.

## Phase 1 — Start: describe, then branch

1. **Clarify the feature with the user before any code.** Ask only what changes the design
   (goal for the player, controls, scope edges, multiplayer expectations, what is explicitly out of scope).
   Read the related feature docs in `Docs/Features/` and only the code they point to.
   Then go through this list and ask about every item the request and the docs leave open (skip the ones that do not apply):
   - multiplayer: what the server decides, what each client sees, a client joining mid-way;
   - edge cases: nothing to act on, no free room, repeated or simultaneous use, death / run end / level change in the middle;
   - content: what is set by hand, in which asset or setting, what happens when it is missing;
   - feedback: what the player sees and hears, including a refusal;
   - neighbours: which existing systems change behaviour (also the Balance lab), what gets saved between runs;
   - scope: what is explicitly not done now.
2. **Branch** from an up-to-date `main` (working tree clean; if not, ask what to do with the changes):
   ```powershell
   git switch main; git pull --ff-only; git switch -c feature/<kebab-name>
   ```
   (`git pull` only if a remote exists.) If the feature extends an existing doc, branch the same way.
3. **Write the feature doc** `Docs/Features/<Name>.md` from `_Template.md` (or extend the existing doc),
   and add its line to the index in `Docs/Features/README.md`. Add two sections after "Что это":
   ```markdown
   ## Требования
   - R1. <testable statement> 
   - R2. ...
   **Вне рамок:** ...
   **Открытые вопросы:** ...

   ## План итераций
   - [ ] 1. <small step> — тест: `TypicalShooter.<Area>.<Case>`
   - [ ] 2. ...
   ```
   Each requirement must be checkable (by an automation test or a described manual check).
   Each iteration should be roughly ≤ 150–200 changed lines of code, ideally touching 1–3 files,
   and leave the project compiling with all tests green.
4. **Choose the design patterns with the user** (part of planning, before any code; steps in `Docs/Technical/Patterns.md`):
   propose 1-3 options with trade-offs and a recommendation, starting from the patterns the project already uses; "no pattern,
   a plain function is enough" is a valid option. Record the choice, the reason and the rejected options in the doc's
   "Шаблоны проектирования" section.
5. **Cross-check the doc before showing it**: every requirement is covered by at least one plan item and one test or manual
   check; every plan item serves a requirement; nothing planned is listed in "Вне рамок"; the requirements do not contradict
   each other, the chosen patterns or the related feature docs; terms match the design's words. Fix what you can, and put
   what only the user can decide into "Открытые вопросы".
6. Show the requirements, patterns and plan to the user, ask whether anything is left to decide and get agreement, then commit:
   `Describe <feature>: requirements and iteration plan`.
7. **Wait for an explicit go before Phase 2.** A written or committed doc is not permission to build: the user adds
   requirements late.

## Phase 2 — Iterate: one small step at a time

For each unchecked plan item:

1. **Test first** (CLAUDE.md "Testing", rules in `Docs/Testing.md`): write the failing automation test, run it, confirm
   it fails for the expected reason. Purely content/Blueprint steps get a manual check instead, written in the doc.
   Before writing it check the test rules: a leaf name in the design's words; content checked by rules, not exact values;
   keys from `InputTestKeys`; PIE on its own map (`TestMaps::StartPIE`); passes under `-NullRHI`.
2. **Implement the minimum** to pass. Keep code split into small units so later reads are cheap:
   - one class / one responsibility per file pair; prefer a new focused file over growing a large one
     (aim for files under ~300–400 lines; if a file you touch is already large, put new logic in a
     helper/separate file rather than appending);
   - each file is a module, not a slice of a bigger one: a purpose in one phrase, a minimal header with the helpers hidden in
     the `.cpp`, explicit one-way dependencies (no cycles), testable without its neighbours. Spreading one class over several
     `.cpp` files does not count: extract a class or a pure function (`Docs/Conventions.md`, "Код").
     `TypicalShooter.CodeStructure.*` guards size and modularity: never add to or raise `CodeStructureKnown.h` to pass;
   - short functions (≈ ≤ 40 lines), named helpers instead of long inline blocks;
   - tests in their own file per area (`Private/Tests/<Area>Tests.cpp`), shared setup in fixtures;
   - no speculative code for later iterations.
   New assets go where `Docs/ContentLayout.md` says and are made by hand in the editor (or via Unreal MCP): no
   committed generator commandlets / scripts, no C++ tables mirroring assets (`Docs/Conventions.md`). Names follow the
   design doc's terms; a renamed term is renamed in code with `[CoreRedirects]`.
3. **Verify**: build (or Live Coding; no new `warning C`), run the suites of what the step changes under `-NullRHI`; the
   whole `TypicalShooter.` + `HarhalHexagonalGrid.` suites run once, at the last step of the task. Never weaken a failing test.
4. **Update the technical docs in the same commit** (`Docs/Technical/`, rules in its README): a new algorithm → `Algorithms.md`
   with a link to an article you opened and checked; a new pattern → `Patterns.md`; a new or changed tool, console command,
   setting → `Tools.md`; a new public entry point → `Api.md`. If the agreed pattern does not fit, go back to the user.
5. **Update the feature doc in the same commit**: tick the plan item, adjust "Как устроено" / "Тесты" /
   "Сверено с кодом" date. If something learned during the step changes the requirements or the plan
   (new constraint, split step, dropped scope), edit "Требования" / "План итераций" now and tell the user
   what changed and why. Requirement changes that alter scope or behaviour need the user's OK first.
6. **Commit** the iteration alone (`git add` specific paths; check `git status` for stray assets):
   imperative message describing the step, e.g. `Inventory: reject transfers to out-of-bounds cells`.
   Plugin changes follow the submodule two-commit rule in CLAUDE.md.
7. Report briefly (what was done, test result, next step) and continue with the next item unless the
   user asked to pause after each iteration.

Keep each diff readable on its own: no drive-by reformatting, no mixing refactors with behaviour changes
(a needed refactor is its own iteration).

## Phase 3 — Finish: merge into main

1. **Check the code against the requirements** first: for each one, point to the code or asset that does it and to the test
   or manual check that proves it (ticked plan items are not proof). Report to the user every requirement that is missing,
   partial or unproven, and every behaviour built beyond the requirements. Do not reword a requirement to fit the code
   without the user's OK; what stays unfinished goes to "Открытые задачи".
   Then: all plan items ticked (or moved to "Открытые задачи" with the user's agreement); requirements reflect
   what was actually built; status in the doc's header updated; full test suites green.
   A new system gets a line in CLAUDE.md's architecture map (no descriptions or statuses there). `Docs/Technical/` covers the feature's algorithms, patterns,
   tools and API.
   **Update `Docs/ContentLayout.md`** (the Content folder layout) together with the other docs, before the PR: every asset
   the feature added or moved is in its place by the rule there (`/Game/<Domain>/<Type>/<Tier|Common>/<Biome|Common>/<Room|Common>`);
   new types / domains / examples go into its tables, its "Сверено с контентом" date is today. Check with
   `git diff main...HEAD --name-only -- Content` that nothing landed outside the layout.
2. Show the user a summary: `git log main..HEAD --oneline` and `git diff main...HEAD --stat`.
   **Ask for confirmation before merging and before any push.**
3. Merge, keeping the iteration history:
   - with a remote (default here — `origin` on GitHub): push the branch, open a PR
     (`gh pr create --base main`, body = requirements summary + iteration list), then on the user's OK
     `gh pr merge --merge --delete-branch` and `git switch main; git pull --ff-only`;
   - local only: `git switch main; git merge --no-ff feature/<name> -m "Merge feature/<name>: <summary>"`,
     then `git branch -d feature/<name>`.
   If the plugin submodule changed, make sure its commits are pushed before pushing main.
