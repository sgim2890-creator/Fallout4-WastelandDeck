# Runtime architecture

## Trace a play session

1. **Entry and compatibility**. `src/plugin.cpp` exports version metadata and `F4SEPlugin_Load`. `abi.h` declares the required interface prefixes. The plugin checks the runtime, editor flag, address database and interfaces before registering the main-thread timer, messaging and serialization. `engine.h` compares 27 IDs and selected function fingerprints, virtual slots and call sites. A database mismatch fails initialization. A changed method can isolate a narrower feature. Never bypass the checks to port to another game version.
2. **Session**. The message handler tracks loading, game-data readiness, new characters and saving. Callbacks exchange snapshots under `serialLock`. `pump` rejects re-entry. `frame` consumes pending changes on the owner thread, then samples settings, foreground window, game menus, player state and level. Normal sampling is nominally every 16 milliseconds. A timer gap over half a second suspends effects for that tick.
3. **Collection**. `Growth::observe` tracks the highest observed level. Initial retroactive credit uses elapsed levels and subtracts carried-over cards. The normal level check runs about every 900 ms during safe gameplay or on a hotkey request. `deal` draws without replacement from enabled, unowned regular and special pools. A saved offer is reused. Only an accepted `take` spends one credit.
4. **Deck**. `Deck::toggle`, `preset` and `restore` apply group, capacity, ownership and enablement checks. Presets validate all eight entries before committing. `index` rebuilds the listener lists for equipped table-driven cards. `advance` ticks cooldowns via compact ID storage and active durations via equipped slots.
5. **Events**. `effects.h` owns death, hit, equip and shot listeners. The queue stores scalar event snapshots under a mutex and is capped at 256 entries. The owner thread drains the queue in `processEvents`. A short hit history connects delayed death events to likely hits. A 15-second paid-victim history suppresses repeated kill payouts. This association is heuristic. Queues can drop new events under load.
6. **Effects**. `tick` takes one gameplay sample. `sample` generates transitions such as reload, low HP or sprint end. `dispatch` checks equipped listeners, conditions and cooldowns. `specialEvent` owns the extra special-card state machines. Some payouts invoke the game immediately. Others apply only while querying a value through the relevant hook. `TimeScale` remembers the previous scale, yields when someone else writes it and restores only owned values. A continuous-slow guard imposes a recovery window.
7. **Presentation**. `ui.h` presents a Windows overlay, selection dialog and toast. Only a confirmed visible panel may own the game input layer and pause increment. `cleanup` drops transient effects, pending event data, input ownership and GDI caches. The plugin stays resident for the game process. There is no live-unload contract.

## Persistent data

| Record | Content |
| --- | --- |
| v1 | 8 IDs, 21 cooldown entries including sentinel 0, depletion latch |
| v2 | 101-entry arrays, favorites and five named presets |
| v3 | 121-entry arrays for 120 cards |
| v4 | v3 plus level, credits, five candidate slots, rerolls spent, PRNG seed, ownership and NEW flags |

The F4SE identifier is `0x314B4457`. The MSVC x64 sizes are 120, 892, 992 and 1272 bytes. A record version and length must match. Older equipped IDs become owned when valid for their old physical slots. Runtime durations, pointer identities, event queues and combo chains are never written. The next eligible frame restores validated data from the pending record. Cooldowns survive unequipping.

## Settings ownership

`Config::load` reads the shipped INI. `syncSettings` checks the MCM user override timestamp at most once per 1.2 seconds. It restores the original card values before applying overrides to prevent multiplier stacking. Defaults for the menu live under `resources/MCM/Config/WastelandDeck`. Per-character management flags queue confirmation in the overlay. The global preferences and the character's co-save are separate.

## Extending safely

Use test doubles in `tests/checks.h` for new native calls. Do not keep raw event pointers for later frames or call game APIs from worker threads. Keep hook ownership checks and independently gate unavailable native methods. Treat a changed runtime, loader ABI or co-save layout as a compatibility project with its own validation.
