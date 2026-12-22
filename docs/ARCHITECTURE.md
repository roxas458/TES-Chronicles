# Engine architecture (0.15.0)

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
  net/           input command codec, framed nonblocking TCP transport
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
- Movement uses fixed 60 Hz simulation and collision substeps. UI overlays prevent local movement. The solo pause screen stops the simulation; a co-op host continues the game while any player opens a menu.
- Render and input are separate from save state. Textures are cached per renderer and freed before SDL renderer destruction.
- Save format 3 includes pack identity, player, stable-ID inventory, every region's NPC state, containers, merchant, ground stock, actor, global time, magic, game story and technology. Restore uses a candidate session and commits only after validation. A temp file is written before the previous save is rotated to .bak. Session v2 imports use the four historical regions and initialize the new locations, shop stock and faction flags. New-format loads do not restock merchants. Save v1 import is not implemented.
- Network play is optional. Solo mode opens no socket. The host alone runs simulation and persists the shared expedition. Each physical avatar has independent position/facing, but quest and resource changes are serialized by the host. Actions are checked against the originating connection slot, the active-region epoch, distance and current game rules.

## 0.15 expedition protocol

`engine/net/LanTransport` handles nonblocking IPv4 TCP on Winsock/POSIX. Frames have a 4-byte big-endian size (1–65,536 bytes); read/write quotas, bounded queues and timeouts limit frame processing. No SDL code or worker thread owns the socket. Ordered/reliable delivery was chosen for small trusted parties, not low-latency competitive multiplayer.

`PartyNet` requires the same TES-COOP/1 protocol and a stamp of gameplay data (a compatibility check, not authentication). The host assigns socket-bound slots 1–3; the local host is 0. Clients send the existing versioned 16-byte input command with sequence/tick gating, or a sequenced action scoped to the current region epoch. They do not submit coordinates, saves, item totals or quest flags. The host advances the existing fixed 60 Hz simulation exactly once and broadcasts poses at 20 Hz. Guests render smoothed poses without predicting gameplay. Validated world snapshots are sent upon join, after actions and once per simulated second. The host resets stale movement and frees a dropped player's slot. Joining again restores the shared campaign and spawns beside the host, not at a remembered guest position.

The host uses a separate atomic party checkpoint in session-v3 format; solo v2 imports and v3 saves are unchanged. Guest state is transient. Joining/hosting does not change solo save files. A graceful host exit saves a living expedition; it does not overwrite the last living checkpoint after incapacitation.

## 0.14 visual pass

The map and save formats are deliberately unchanged. `FrameGrid` derives source coordinates from the actual atlas; all actors and terrain still occupy the same logical world bounds. The six campaign regions opt into color and lighting profiles in the SDL layer. Shadow-edge rectangles are batched; offscreen cells are culled; small lamps in connected rune strips share a glow. Reduced effects retain gameplay landmarks, but remove wall decorations and motes and reduce light overdraw. The minimap is generated once per region and falls back to the tile view if the SDL texture cannot be created.

`atlas_render_test` tests 32- and 64-pixel synthetic atlases through SDL's software renderer as well as minimap pixels. It also checks that a 2× display preserves individual HD texels, reduced mode uses compact samples, and the fractional 1.6× default display scale does not expose gaps between tiles. `lost_dwemer_capture` renders a game scene with real pack assets, using the normal game/HUD rendering path. Save migration and game rules are covered separately by the existing headless tests.

A like-for-like Linux SDL software-renderer check at 800×450 measured the world pass (terrain, actors and lighting; HUD, input, and frame limits excluded). Median times in milliseconds for 0.13 → 0.14 were Halls **3.40 → 3.42**, Ashland **3.15 → 3.11**, and Siphon **5.08 → 4.00**. These are medians of three alternating runs with 12 warm-up frames and 120 timed frames per scene; they are not Windows hardware or whole-game FPS measurements.

## Extending the series

1. A new game gets a separate folder in `games/`, a content pack and an SDL executable (see Lantern Isle).
2. Keep rules and lore within the new game's folder. Put genuinely reusable improvements into the engine with a regression test.
3. Validate its pack and add a roundtrip test. Reuse shared UI and rendering before writing new platform code.
4. Extend versioned content/save formats explicitly; never reinterpret an old field silently.
5. Keep original content and asset licensing traceable. Do not add extracted proprietary game files.
