# Wasteland Deck credits

**[sgim2890-creator](https://github.com/sgim2890-creator)** created [Wasteland Deck](https://github.com/sgim2890-creator/Fallout4-WastelandDeck), directed the design, balance and UI, and tested earlier builds in game. AI coding tools assisted with implementation, debugging and review. When publishing a fork or a mod pack, please keep the creator credit and a link to the original repository.

## Game and runtime

- [Fallout 4](https://store.steampowered.com/app/377160/Fallout_4/) by Bethesda Game Studios, published by Bethesda Softworks. The plugin refers to forms in the installed game.
- [F4SE](https://f4se.silverlock.org/) by Ian Patterson, Stephen Abel and Brendan Borthwick. [Plugin interfaces](https://github.com/ianpatt/f4se/blob/master/f4se/PluginAPI.h) and [save/load messages](https://github.com/ianpatt/f4se/blob/master/f4se/Hooks_SaveLoad.cpp) inform the local ABI declarations.
- [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327?tab=description) by Ryan, uploaded by Fudgyduff. Players install the matching database separately.
- [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497?tab=description) by reg2k, Neanka and shadowslasher410. The mod supplies its own Korean data files for this optional menu.
- [Mod Organizer 2](https://github.com/ModOrganizer2/modorganizer) by the Mod Organizer team is the recommended installer.

## Reference material and tools

- [CommonLibF4 by Ryan](https://github.com/Ryan-rsm-McKenzie/CommonLibF4) and [LucaDotGit's CommonLibF4](https://github.com/LucaDotGit/CommonLibF4) have different licenses. The earlier project's MIT notice is retained for the former. The latter was consulted for engine interfaces. This build does not compile or link either library.
- Earlier development notes credit the creator's local **Wasteland Fire Support** and **Modern ADS** projects as integration references. They are not dependencies. The public ABI declarations document the binary layout used by this plugin.
- The panel and icons are drawn by this project using Windows GDI and DWM. Windows supplies Malgun Gothic and Consolas. There is no external artwork or sound pack.
- Microsoft Visual Studio, MSVC and the Windows SDK provide compilation and system interfaces. Kitware's CMake and CTest build and check the project. Python Software Foundation's Python is used for packaging.

See [third-party notices](THIRD_PARTY_NOTICES.md) for terms and distribution boundaries.
