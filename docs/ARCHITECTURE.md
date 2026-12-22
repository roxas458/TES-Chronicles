# Engine architecture (0.13.0)

```
engine/
  core/          fixed step, camera, entity handles, save transaction
  content/       pack, catalog, declarative dialogue, locale
  world/         tile maps, A*, population, RuntimeWorld, actors
  rpg/           inventory, legacy character and magic
  graphics/      SDL texture cache, atlas renderer, depth sorting, lighting
  platform/      keyboard, SDL gamepad and preliminary touch
  ui/            reusable panels, text, buttons and bars
  audio/         SDL procedural ambience and cues
  net/           versioned transport-neutral command codec
games/
  lost-dwemer/   game-specific session, UI, story/technology, content
  second-demo/   Lantern Isle, independent SDL program + content
shared/assets/   reusable font and additive light texture
tools/           compiler driver, pack validation, map editing, art generation
tests/           legacy and new regressions
```

## Boundaries

- `chronicles_engine` is a C++20 library without SDL dependencies.
- `chronicles_sdl` depends on SDL3 and the engine. A game owns its own application loop, scene and UI actions.
- `lost_dwemer_rules` owns the specific progression, tonal technology and session composition. Legacy public rules (`Character`, `Magic`, `Actor`, `Story`, `Regions`) are kept for compatibility; some are still Lost Dwemer-shaped and must not be mistaken for fully generic RPG systems.
- Lantern Isle directly links the engine and presentation library, not the Lost Dwemer rules.
- The lightweight render ECS uses generation-checked handles, component data, and stable Y ordering. It is not a full gameplay ECS. The existing game uses transient render entities; gameplay remains in explicit typed simulation state.
- Data files use stable item, pack and region IDs. The Lost Dwemer retains the first six legacy item indexes because its technology and actor rules use them. New games may use arbitrary catalogs up to 256 records, with currency first.
- World state is initialized for every region. All residents progress on the same integer game clock, even when a region is inactive. Maps are small and cached by value; large-world asynchronous streaming/eviction is not yet implemented.
- Movement uses fixed 60 Hz simulation and collision substeps. UI overlays prevent movement; simulation continues during overlays.
- Render and input are separate from save state. Textures are cached per renderer and freed before SDL renderer destruction.
- Save format 3 includes pack identity, player, stable-ID inventory, every region's NPC state, containers, merchant, ground stock, actor, global time, magic, game story and technology. Restore uses a candidate session and commits only after validation. A temp file is written before the previous save is rotated to .bak. Session v2 imports use the four historical regions and initialize the new locations, shop stock and faction flags. New-format loads do not restock merchants. Save v1 import is not implemented.
- Networking currently supports a fixed-size, little-endian, version-checked command packet and replay/tick-window validation. No transport, connection, server, client prediction or multiplayer gameplay exists yet.

## Extending the series

1. A new game gets a separate folder in `games/`, a content pack and an SDL executable (see Lantern Isle).
2. Keep rules and lore within the new game's folder. Put genuinely reusable improvements into the engine with a regression test.
3. Validate its pack and add a roundtrip test. Reuse shared UI and rendering before writing new platform code.
4. Extend versioned content/save formats explicitly; never reinterpret an old field silently.
5. Keep original content and asset licensing traceable. Do not add extracted proprietary game files.
