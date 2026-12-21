# Раскладка контента

**Статус:** ✅ весь контент разложен по схеме (`Levels`, `Enemies`, `Items`, `UI`, `Characters`, `Weapons`, `Input`, `Framework`, `Prototyping`, `ThirdParty`).

> **Генераторы удалены (2026-12-21, [RemoveGenerators.md](RemoveGenerators.md)).** Коммандлеты `-run=Apply*Content` /
> `ImportHudAssets` и их `.cpp`, упомянутые ниже, больше не существуют: ассеты, которые они создали, правятся руками в
> редакторе. Упоминания — история того, как ассеты появились.

## Что это
Единое правило, где лежит ассет: `Content/<Домен>/<Тип>/<Ярус|Common>/<Биом|Common>/<Комната|Common>/`. Чтобы найти
всё, что относится к биому или комнате, и чтобы генераторы и люди клали новое в одно и то же место. Само правило и
таблицы типов — в [Docs/ContentLayout.md](../ContentLayout.md).

## Требования
- R1. Ассет уровня лежит в `/Game/Levels/<Тип>/<Ярус>/<Биом>/<Комната>`; тип задаёт префикс имени
  (`ContentLayout::GetLevelsType`) — тест `TypicalShooter.ContentLayout.Types`.
- R2. Стиль каталога — в своём ярусе, под биомом, если он фирменный, иначе под `Common`, комната `<Вид>_<Стиль>`;
  биом — `<Ярус>/<Биом>/Common`; серые шаблоны — `Common/Common/<Вид>_<Стиль>` или `Common/Common/Common`, тестовый
  биом — `Common/Test/Common` — тесты `TypicalShooter.ContentLayout.Paths`, `RunBiomes.StyleAssets`, `RunBiomes.BiomesValid`.
- R3. Генераторы (`ApplyLevelGenContent`, `ApplyBiomesContent`, `ApplyEnemyContent`) создают ассеты по этому правилу.
- R4. После переноса нет ссылок на старые пути (`SourceArt/ContentLayout/find_stale.py`), блупринты компилируются без
  `Failed to load`, все тесты зелёные.
- R5. `Docs/ContentLayout.md` описывает раскладку и обновляется в конце каждой фичи перед PR (`feature-workflow`).
- R6. Остальной контент — по той же схеме в `<Домен>/<Тип>/Common/Common/Common`: `Items` (предметы, лут, иконки), `UI`,
  `Characters` (манекены, анимации, персонаж игрока), `Weapons`, `Input`, `Framework` (режим игры, контроллер),
  `Prototyping` (шаблонные серые меши и материалы); собака — в `Enemies`; купленный пак — `ThirdParty/PA_UrbanCity` со
  своей структурой — тест `TypicalShooter.ContentLayout.SharedPaths`, генераторы `ApplyInputContent` / `ImportHudAssets` /
  `ApplyPowerSourcesContent` на новых путях.

**Вне рамок:** переименование ассетов (только места), перезапись истории git ради места в LFS.
**Решено:** шаблонный контент — `Framework` (режим игры, контроллер), `Characters` (персонаж, руки), `Prototyping`
(серые меши и материалы).

## План итераций
- [x] 1. `ContentLayout` (тип по префиксу, пути, серые места) — тесты `TypicalShooter.ContentLayout.Types` / `.Paths`.
- [x] 2. Перенос `Levels` и `Enemies` (2276 ассетов), генераторы и тесты на новых путях, `Docs/ContentLayout.md`,
  шаг в `feature-workflow`.
- [x] 3. Остальные домены (R6, 235 ассетов) — тест `TypicalShooter.ContentLayout.SharedPaths`.

## Как устроено
- [ContentLayout.h](../../Source/TypicalShooter/Public/Content/ContentLayout.h): `GetLevelsType`, `GetLevelsPath`,
  `GetGreyScope` / `GetGreyPath`, `GetFolder`, `GetTierFolder`, `ToObjectPath`.
- `BiomeContent::GetStyleScope` / `GetStyleAssetPath`, `GetBiomeScope` / `GetBiomeAssetPath` — места ассетов каталога.
- `ContentLayout::GetSharedFolder` / `GetSharedPath` — ассеты вне комнат (`GameInput::GetActionsFolder` /
  `GetContextsFolder`).
- `LevelGenContent::AssetPath` (серые генераторы) = `ContentLayout::GetGreyPath`.
- Перенос делали скрипты `SourceArt/ContentLayout/` (удалены вместе с генераторами, [RemoveGenerators](RemoveGenerators.md));
  ручной порядок — в [Docs/ContentLayout.md](../ContentLayout.md#как-переносить).

## Тесты
`TypicalShooter.ContentLayout.Types`, `.Paths`, `.SharedPaths`; контент — `TypicalShooter.RunBiomes.*`,
весь набор `TypicalShooter.` + `HarhalHexagonalGrid.`.

## Ограничения и грабли
- Переименование ассета, на который ссылается дефолт C++-класса или настройки (в т. ч. локальные
  `Saved/Config/.../EditorPerProjectUserSettings.ini`: недавние карты), в headless отменяется — сначала пути в коде и конфигах.
- OFPA-карта переносится только загруженной, иначе её внешние актёры остаются на старом месте.
- Пачки переименований оставляют ссылки на старые пути у ассетов из других пачек — чинится временными `CoreRedirects`
  и пересохранением.
- Пачки переименований теряли ссылки наборов тайлов на свои тайлы (11 наборов) — найдены `compare_refs.py`, восстановлены
  `repair_tilesets.py` из оригиналов.
- Пересохранение карты в коммандлете стирает построенный навмеш; `Enemies.Cover.Flow` ловит это (враг без точки стояния) —
  `rebuild_navigation.py` в режиме редактора (в коммандлете сборка навигации заблокирована).
- Ссылки монтажей `AM_Rifle_Fire` / `AM_Interact_Placeholder` на `MM_Pistol_Fire` движок отбрасывает при загрузке (и у
  оригинала): после пересохранения их нет, сегменты монтажей те же.
- Внешние актёры карт не загружены при переименовании и остаются на редиректорах — их чинит шаг 4 (`resave.py`); настройки
  мира (`GameMode`) — только явным пересохранением `WorldSettings`.
- `ResavePackages -FixupRedirects` трогает и контент движка — не использовать.

---
_Сверено с кодом: 2026-12-21_
