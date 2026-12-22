# Creating another game

The simplest example is `games/second-demo/assets`.

All text files use UTF-8 and LF or CRLF. Identifiers use lowercase ASCII letters, numbers, underscores and hyphens; keep them stable across releases.

| File | Format |
| --- | --- |
| game.txt | First line CHRONICLES_PACK 1; second pack ID; third display title |
| regions.txt | id\|display name\|map filename\|theme\|spawn x in pixels\|spawn y in pixels |
| citizens.txt | name\|profession\|faction; optional fourth field limits citizen to a region |
| items.txt | id\|display name\|weight\|price\|slot; slot -1, 0 or 1 |
| choices.txt | option id\|label\|space-separated requirements\|space-separated assignments (game-specific optional input) |
| ui_en.txt / ui_ru.txt | key=value; game application chooses which keys to localize |

Currency must be the first item, weight 0, price 1, slot -1. Maps are rectangular, max 256 × 256 cells; tiles are 32 × 32 world pixels. `#` wall, `m` machine/obstacle, `.` floor, `+` light floor. Coordinates are zero-based. The current renderer knows three themes: bronze, ash, volcanic (default bronze).

Dialogue example: `report|Report discoveries|stage==1 clues>=2|stage=2 done=1`. Rules read and set integer variables; actual inventory effects remain game-controlled. This is a simple declarative interpreter, not Lua.

Run `chronicles-pack-check <asset directory>` for validated load, one simulation hour, and save roundtrip. To inspect or change tiles, use `python3 tools/map_edit.py MAP --inspect` or `--set X Y TILE`. Editor rejects disconnected walkable areas. Re-run the pack checker after changing maps or spawns.

The graphics example expects a 6-column by 3-row 32-pixel terrain atlas and 3-column by 4-row character atlases. Shared font and light files must be copied beside the game's asset files. Generate the included original BMPs via `tools/generate_art.py` (Pillow and DejaVu Sans Mono required); pre-generated files are included so these are optional development tools.
