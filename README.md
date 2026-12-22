# TES Chronicles

**0.14.0 — Atmospheric HD Pixel Art**

An unofficial, independent 2D RPG project written in C++20 with SDL3. The first game, *The Lost Dwemer*, explores an original fictional adventure inspired by ancient fantasy engineering. All included game art and sound are original or generated for this project; no assets extracted from existing Elder Scrolls games are included. This project is not affiliated with Bethesda or ZeniMax.

## What's new in 0.14.0

- Original 64-pixel terrain and character art for *The Lost Dwemer*: bronze halls, ash-covered streets and volcanic machinery. The world still uses 32-unit cells; movement, collisions, saves and controls are unchanged.
- Connected wall edges, soft contact shadows and occasional wall-mounted props add depth. Lanterns breathe slowly, adjacent runes share light, and different regions have their own light, dust or ember colors. Walking citizens face the direction of their route.
- **F4** switches between full and reduced effects. On slower PCs, set **`CHRONICLES_LOW_FX=1`** before launch to start in reduced mode. No shaders, new runtime libraries or downloaded assets are required.
- The minimap is drawn from cached terrain instead of a separate rectangle for each tile every frame. The renderer still accepts the 32-pixel sheets used by *Lantern Isle*.
- Reproduce a gameplay screenshot with `lost_dwemer --capture siphon siphon.bmp 1080` (region ID, BMP path, optional minute of day). This offscreen mode uses a fresh character and never loads or writes player saves.

## What's new in 0.13.0

- Two original regions, **Ember Siphon** and **Archive of Two Voices**, extend the travel map to six. Their pump keeper and reading court give the new sites different layouts and objectives.
- Continue the existing Halls story: carry the pump record to the Archive. Commit to the Guild, to the Delegation, or earn both factions' trust for a joint charter. The three endings are mutually exclusive and grant different rewards.
- Two regional contracts: trade a Siphon crystal for the Guild's favor in City of Brass, or supply copper and ash salt to repair the Ashland well. The journal tracks each contract and faction standing. Council choices are filtered by location, progress and supplies.
- **66 scheduled residents** across six regions (60 in the four existing areas), **18 item types**, and regional shop and chest inventories. Original residents and item IDs keep their order.
- Continue a 0.12.0 character directly. New regions start with their own supplies and follow the saved clock. The expansion test also loads an actual save produced by 0.12.0 and exercises all three endings.

### Starting the new chapter

New players: speak to a council artisan, choose research or diplomacy, then tune the Resonant Halls device to **1 / 3 / 2** and report back. Players who already finished that story can travel straight to **Ember Siphon** on the map. Find the eastern pump, tune it, then report to the keeper at the entrance. The next stop is the reading court inside the **Archive of Two Voices**. Use **J** for objectives, including both optional faction errands.

## Engine and game framework

- Reusable headless simulation library and separate SDL presentation library.
- Validated packs with stable region and item IDs, configurable citizen rosters and dialogue rules.
- Independent regional inventories, actors, reputation and technology; global game clock.
- New 48 × 30 tile maps, regional art palettes, 4-direction sprite sheets, depth sorting, ambient lighting, minimap.
- Main menu, character creation, clickable HUD, inventory, dialogue, journal and travel panels; partial Russian UI translation.
- Keyboard, mouse, preliminary gamepad and touch input; procedural ambient audio.
- Versioned transactional saves with backup rotation.
- Transport-neutral command codec for future co-op; no active network transport.
- Independent graphical sample, **Lantern Isle**, using the same engine with different content and no Lost Dwemer game rules.
- Manual compiler driver, map editor CLI and headless regression tests.

## Play (Windows build)

Extract the complete archive. Run `lost_dwemer.exe`; keep the DLLs and `assets` beside it. The separate `lantern_isle` folder contains the sample application. Do not launch an EXE directly from the ZIP.

**Controls:** WASD move · E/F interact · Space encounter · 1–3 magic · I bag · J journal · M travel · F5 save · F9 load · F1 controls · F2 sound · F3 partial UI language · F4 full/reduced effects · Esc close/menu. UI buttons support mouse. Touch and gamepad are experimental.

The same save slot is retained. The loader accepts 0.12.0 session v2 and 0.13/0.14 session v3; pre-0.12 formats are not imported. Back up the old save before saving from 0.13.0: the newer format is not readable by 0.12.0.

## Build and develop

See [build instructions](docs/BUILD.md), [architecture](docs/ARCHITECTURE.md), [content pack guide](docs/CONTENT_PACK.md) and [development context](DEVELOPMENT_CONTEXT.txt).

The engine is a foundation, not a feature-complete RPG or production co-op engine. Lua/ENet, verified Android/iOS packaging, advanced scripting, streaming large worlds and full localization remain future work.
