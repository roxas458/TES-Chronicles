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

Terrain uses six columns (three floors, wall, mechanism, light floor) by three theme rows. Actors use three walk frames by four directions: north, east, south, west. Frames must be square, either **32 or 64 source pixels**; source size does not change the 32-unit world grid. Optional `decor.bmp` is a keyed 4×3 sheet attached only to wall cells. All character/prop transparency uses pure magenta (255,0,255). Shared font and light files live beside the game assets.

BMPs are shipped ready to use. To regenerate the original HD campaign art, run `python3 tools/generate_hd_art.py`. For the legacy sample and shared UI, run `python3 tools/generate_art.py` (Pillow and DejaVu Sans Mono); this no longer overwrites the HD campaign sheets.
