# Contributing

Reports in Korean or English are welcome. Use the bug form for a reproducible issue. Describe feature requests separately. Please do not attach complete saves, binaries, personal paths or entire logs. Strip names, account IDs and tokens before sharing a short excerpt.

## Changes from modders

1. Read [architecture](docs/ARCHITECTURE.md), [card changes](docs/CARD_MODDING.md) or [UI changes](docs/UI_MODDING.md) and [third-party terms](THIRD_PARTY_NOTICES.md).
2. Work in a fork. Preserve numeric IDs, save compatibility and safety checks. Explain player-visible changes, include focused tests, and separate compiled results from game observations.
3. Follow [BUILD.md](BUILD.md). Keep generated files, game assets, local INI overrides, caches and developer paths out of commits. Check Git authorship and use a privacy-safe email.
4. Submit only content you have the right to contribute under this project's license. Identify dependencies, outside code, licensing and AI assistance. Source changes to a released plugin should be public with the matching binary.

## In-game checklist for a separate MO2 profile

- Install just the required versions. Check the startup line, K, focus changes, game menus, combat restrictions, resolution changes, keyboard and mouse. Confirm input, VATS and time recover after close.
- Check level 1, an existing character, more than one level gained, a skipped pick, reload with the same candidates, a reroll and the last remaining card. Verify earned access after free mode ends.
- Equip and remove cards, repeat a kill, change weapons, trigger a slow effect, die and reload. Verify no extra payout, stuck time, input lock or active bonus on a different character.
- Save, load and rename a preset. Confirm the old build's legitimate equipped cards survive migration. Repeat without MCM and then with settings overrides.
- Add the intended mod list. Compare sprint, shot, stagger, hit and kill events with the minimal profile. Record the card IDs and any compatibility warnings. A preview-only window is a safety fallback.

## 한국어 제보 안내

게임·F4SE·모드 버전, 카드 번호, 장착 조합, 재현 순서와 예상 결과를 적어 주세요. 다른 모드가 없는 테스트 프로필에서도 같은지, MCM 사용 여부와 창 모드를 알려 주시면 도움이 됩니다. 로그에서 개인정보와 로컬 경로를 지워 주세요. 저장 파일이나 인증 정보는 올리지 마세요.
