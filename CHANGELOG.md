# Changes

## v0.4.1-beta — first public beta

Based on the local v0.4.0 build. No new cards or balance adjustments. Card order, rules, base values, MCM defaults, eight-slot layout, presets and version 4 save format are preserved.

| Area | Previous behavior | Public beta |
| --- | --- | --- |
| Events | An unavailable source could stop later subscriptions | Subscribe independently, remember successful sinks and retry only unavailable eligible sources. Skip unneeded callbacks with an empty deck |
| Co-save | A new record was pending until the next timer. Failed loads could request a session resume | Publish the read record under the lock immediately, clear failed-load state and isolate short records |
| Input | The separate VATS layer could survive focus loss or an intervening menu | Release the owned layer during suspension. Avoid repeat panel opens and check host size and position during idle display |
| Drawing | Some GDI allocations survived session transitions or failed allocation attempts | Release cached objects on session cleanup and reset partial surfaces on failure |
| Settings and safety | A removed MCM override could leave previous opacity. Serial function checks were incomplete | Start from fresh defaults, validate required callbacks, reject invalid IDs and protect the timer callback |
| Packaging | Local paths and old generation scripts were present | Use portable tests, explicit release inputs and compact compatibility fingerprints. Retain address and virtual function checks |

## Earlier local versions

- **0.4.0** introduced the level-up draft, owned collection and v4 co-save.
- **0.3.0** extended the pool to 120 cards and added MCM controls.
- **0.2.0** expanded the first 20 cards to 100 with deck management tools.
- **0.1.x** established the first deck and Windows interface.

The author tested earlier builds in game. The beta requires new in-game checks, particularly with competing native plugins.
