# Источники звуков босса HC-CENTAUR

Черновые звуки. Каждый сведён из нескольких записей. Лицензий две.

**CC0** (указывать автора не требуется), с opengameart.org:

| Набор | Автор | Страница |
|-------|-------|----------|
| 100 CC0 metal and wood SFX | rubberduck | https://opengameart.org/content/100-cc0-metal-and-wood-sfx |
| 25 CC0 bang / firework SFX | rubberduck | https://opengameart.org/content/25-cc0-bang-firework-sfx |
| Rocket launch | qubodup | https://opengameart.org/content/rocket-launch |
| Synthesized explosion | qubodup | https://opengameart.org/content/synthesized-explosion |

**Pixabay Content License**: можно менять и использовать в игре без указания автора, нельзя раздавать сами файлы отдельно. Скачаны вручную; источник и лицензия
определены по именам файлов.

| Файл | Автор | Где слышен |
|------|-------|-----------|
| engine-start-86242 | freesound_community | ковш, ракетница, смена фазы, гибель, оглушение |
| robot-heavy-mechanical-footsteps-194039 | daviddumaisaudio | копыта, рытьё, удар ковшом |
| powerful-ground-impact-355967 | koiroylers | удар ковшом, стена, копыта, взрыв бака |
| metal-slam-5-189786 | floraphonic | удар ковшом, стена, ракетница, броня |
| squeak-metal-ps-010-389402 | audiopapkin | ковш, ракетница, рытьё |
| bullet-hit-metal-84818 | freesound_community | выстрел в ковш |
| bullet-ricochet-on-a-metal-surface-1-432479 | kebabus16 | выстрел в ковш |

Репозиторий публичный, поэтому здесь лежат только сведённые звуки из CC0 (`Salvo`, `RocketBlast`). Записи с Pixabay и сведённое из них в git не кладём:
они есть только внутри ассетов игры.

Чтобы заменить звук, переимпортируйте `Content/Enemies/Sounds/Tier1/Common/Common/S_Centaur_<имя>_<номер>`. Чтобы добавить вариант, импортируйте новую
запись и впишите её в `Recordings` ассета `MS_Centaur_<имя>`.
