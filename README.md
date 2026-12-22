# TES Chronicles

**0.12.0 — Unified RPG Engine & Game Framework**

An unofficial, independent 2D RPG project written in C++20 with SDL3. The first game, *The Lost Dwemer*, explores an original fictional adventure inspired by ancient fantasy engineering. All included game art and sound are original or generated for this project; no assets extracted from existing Elder Scrolls games are included. This project is not affiliated with Bethesda or ZeniMax.

## What's in 0.12.0

- Reusable headless simulation library and separate SDL presentation library.
- Validated packs with stable region and item IDs, configurable citizen rosters and dialogue rules.
- Independent regional inventories, actors, reputation and technology; global game clock.
- New 48 × 30 tile maps, regional art palettes, 4-direction sprite sheets, depth sorting, ambient lighting, minimap.
- Main menu, character creation, clickable HUD, inventory, dialogue, journal and travel panels; partial Russian UI translation.
- Keyboard, mouse, preliminary gamepad and touch input; procedural ambient audio.
- Versioned transactional saves with backup rotation.
- Transport-neutral command codec for future co-op; no active network transport.
- Independent graphical sample, **Lantern Isle**, using the same engine with different content and no Lost Dwemer game rules.
- Manual compiler driver, map editor CLI and 16 regression tests.

## Play (Windows build)

Extract the complete archive. Run `lost_dwemer.exe`; keep the DLLs and `assets` beside it. The separate `lantern_isle` folder contains the sample application. Do not launch an EXE directly from the ZIP.

**Controls:** WASD move · E/F interact · Space encounter · 1–3 magic · I bag · J journal · M travel · F5 save · F9 load · F1 controls · F2 sound · F3 partial UI language · Esc close/menu. UI buttons support mouse. Touch and gamepad are experimental.

A new save format is used in 0.12.0. Older saves are not automatically imported.

## Build and develop

See [build instructions](docs/BUILD.md), [architecture](docs/ARCHITECTURE.md), [content pack guide](docs/CONTENT_PACK.md) and [development context](DEVELOPMENT_CONTEXT.txt).

The engine is a foundation, not a feature-complete RPG or production co-op engine. Lua/ENet, verified Android/iOS packaging, advanced scripting, streaming large worlds and full localization remain future work.
