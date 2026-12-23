# Wasteland Deck

[한국어 안내](README_KR.md) · [Build](BUILD.md) · [Card modding](docs/CARD_MODDING.md) · [UI modding](docs/UI_MODDING.md)

**Fallout 4 · v0.4.1-beta · Windows x64 · Korean in-game interface**

Created by [sgim2890-creator](https://github.com/sgim2890-creator) · [Download the MO2 ZIP](https://github.com/sgim2890-creator/Fallout4-WastelandDeck/releases/download/v0.4.1-beta/WastelandDeck-v0.4.1-beta-MO2.zip)

Wasteland Deck turns a level-up into a choice of cards alongside your normal perks. Keep the cards you unlock and change your loadout to suit your weapon, the next fight or a trip into town. This public beta is intended for players who want to experiment and modders who want to change how the deck works.

## First session

1. During normal gameplay press **K**. The panel opens over the game. If it only previews for four seconds, see compatibility below.
2. At level 1 you start with no unlocked cards. By default each additional level gives one choice. On first use an existing character receives choices for past levels, accounting for migrated equipment.
3. Choose one of up to three different enabled, unowned cards by clicking or pressing its number. Press **Enter** to confirm. A new level can open this screen automatically outside combat and other menus. Press **Esc** to back out and **B** in the deck to return to a pending choice. Saving preserves the offer and unused choices.
4. Equip an unlocked card. **Hold Your Breath** slows time while scoped. **Time Traveler** drains AP when aiming and trades away VATS. A special card's drawback matters while equipped. The panel shows duration and cooldown.
5. Try a different loadout outside combat. Removing a card stops its timed bonus while its cooldown continues. Per-character data lives in the F4SE co-save.

There are **120 cards** and **8 slots** by default.

| Category | Cards | Slots |
| --- | ---: | ---: |
| Combat | 35 | 3 |
| Survival | 25 | 2 |
| Support | 25 | 2 |
| Special | 35 | 1 |

## Controls

| Action | Input |
| --- | --- |
| Open or close | K. Esc backs out, clears filters or closes |
| Browse | Tab or Shift+Tab, arrows, wheel, Page Up or Page Down |
| Inspect or equip | Left click to select. Right click, the equip button, Enter or Space to toggle |
| Search | / then digits or Latin letters. Paste Korean with Ctrl+V. Enter accepts. Search is limited to 16 UTF-16 units |
| Favorite, filter, sort | F or star, G, S |
| Presets outside combat | Ctrl+1–5 saves. 1–5 applies. F2 renames the selected bank |
| Reward | B opens. 1–5 or click selects. Enter confirms. R rerolls if enabled |

## Requirements and installation

- Target only **Steam Fallout 4 1.11.240.0 on Windows x64**, [F4SE 0.7.9](https://f4se.silverlock.org/) and [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327) with `F4SE/Plugins/version-1-11-240-0.bin`. Other game builds and VR are unsupported. This target was checked against installed files. The beta still needs live playtesting.
- [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497) for this runtime is optional. Install Korean font support in Windows if text is missing. No separate card art, sound pack, ESP, Papyrus scripts or CommonLibF4 installation is required.
- Back up each **.fos and matching .f4se** together. Use a separate MO2 test profile with its own saves. Install F4SE per its instructions and enable Address Library and optional MCM.
- In MO2 install **WastelandDeck-v0.4.1-beta-MO2.zip** directly, enable one copy and check the virtual Data tab for `F4SE/Plugins/WastelandDeck.dll`. Leave the ZIP root intact. Launch **f4se_loader.exe** through MO2. Borderless windowed mode is recommended.

## Settings, updating and removal

The Korean MCM pages control access, 3–5 choices, optional rerolls, automatic prompts, slot limits, balance, display and per-card switches. The character management switches queue a request for confirmation after you return to the game. Free access preserves real unlocks. Turning it off removes cards you did not earn. Disabling growth stops new choices. Resetting progress does not refund past levels.

Without MCM, edit `F4SE/Plugins/WastelandDeck.ini` before starting the game. Hotkey 75 is the Windows virtual key for K. Keep diagnostic keys off unless troubleshooting. MCM writes overrides in `MCM/Settings/WastelandDeck.ini` under virtual Data, possibly in MO2 Overwrite. Overrides take precedence. Avoid binding menu controls or quickload to the same key.

For updates, close the deck, make a backup, quit the game, disable the previous package and install the new ZIP as a separate mod. Compare your overrides with the shipped defaults. This version reads records 1–4 and writes version 4. Older formats carry over valid equipped cards. Temporary effects are not restored. To uninstall, unequip cards, close the panel, exit the game, disable the mod and restore a pre-install save pair. Items already granted may remain in later saves. Never unload the DLL during play.

## Compatibility and reports

- The Windows overlay can be hidden by exclusive fullscreen or other overlays. If the game cannot safely lock input, the panel can fall back to a short read-only preview. Combat swaps are off by default. Presets and rewards require leaving combat.
- Conflicting plugins can disable individual hooks or delay event subscriptions. Sprint, stagger and event rewards are especially worth testing in large mod lists. Rapid fire, custom ammunition, scopes and delayed kills can affect event attribution. Some card descriptions show default values after tuning.
- Check `Documents/My Games/Fallout4/F4SE/WastelandDeck.log` and `f4se.log`. File an Issue with the version, card IDs, reproduction steps and a **redacted** excerpt. Do not post complete saves or private paths. See [contributing](CONTRIBUTING.md).

## Source, credit and risk

Source is included with this public beta. Modify the UI or HUD, learn from the effects, share forks and include the original work in packs under [MIT](LICENSE). Retain the license and copyright notice. Please credit **sgim2890-creator** and keep the [original Wasteland Deck repository link](https://github.com/sgim2890-creator/Fallout4-WastelandDeck). Follow [F4SE's plugin-source guidance](https://github.com/ianpatt/f4se/blob/master/f4se_readme.txt) and [third-party terms](THIRD_PARTY_NOTICES.md). Do not bundle dependencies without permission.

The creator directed design and in-game testing. AI tools assisted with coding, debugging and review. This unofficial fan mod may contain errors. Fallout and its assets belong to their respective owners. Read the [beta notice](DISCLAIMER_EN.txt), [credits](CREDITS.md) and [changes](CHANGELOG.md).
