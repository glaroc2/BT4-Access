# BT4 Access: Budokai Tenkaichi 4 with a screen reader

This is a fork of [BT4decomp](https://github.com/NauTaro/DBZ-BT4-Tag-Team-Decomp) that blind players can play from the title screen to an online match. It is unofficial: please report problems with it here, not to the BT4decomp team. It is based on BT4decomp 0.1.40.0 R5 2.1 (tag `v0.1.40.0-R5.4`).

**[Download it for Windows](https://github.com/glaroc2/BT4-Access/releases/latest)**: the steps are on that page. You need your own BT4 B14 Rev2 disc image.

## What is read aloud

- The main menu, story mode, character and stage select, Z Warriors, Tag Team, the options, the settings window (F1) and the setup program.
- Story mode's event texts, which have no voice.
- In fights: technique names, who won and, if you want them, health, ki, where the rival is and other alerts. Each one is a sound, speech or off, in the settings' Accessibility tab.
- Subtitles, which can be turned off.
- Online: sign-in, Quick Match, Ranked, room codes and addresses, public rooms, lobbies and their chat, tournaments, Tag Team rooms, the online rules and Dios Tube.

When you type a password, the reader says only how many characters it has. On the on-screen keypad it does say each letter you move to, so use headphones or the keyboard.

Speech goes to NVDA or JAWS when one is running, and otherwise to the Windows voice.

## What has been tested

- Windows only.
- Online matches between this version and the official R5 2.1 program, on one computer: hosting from either side, several fighters, with added lag and rollback. The two games' states never differed.
- Not tested: signing in, Quick Match, Ranked, the live room list and Dios Tube's list on the real online service, and a whole Tag Team match online.

## Building

1. Follow the [build tool reference](tools/review/README.md) and the [port guide](docs/port/README.md).
2. Get `prism-windows-x64.zip` from [Prism 0.18.3](https://github.com/ethindp/prism/releases/tag/v0.18.3) and put its `prism.dll` (in `dynamic/release/bin`) beside the game's program. The reader stays off without it.

You need your own compatible BT4 B14 Rev2 disc image. No game data is included here.

## Credits

- [NauTaro](https://github.com/NauTaro) and the BT4decomp contributors: the PC version of Budokai Tenkaichi 4 that this is built on.
- [z3xox](https://github.com/z3xox) and the [Tenkaichi3Decomp](https://github.com/z3xox/Tenkaichi3Decomp) contributors: the decompilation, the PC port and its first menu reader.
- [piapenia](https://github.com/piapenia): fight sounds and alerts, the spoken setup, controller button names, controller setup by voice and the move list ([Tenkaichi3Decomp pull request 266](https://github.com/z3xox/Tenkaichi3Decomp/pull/266)).
- [covas2003](https://github.com/covas2003) and [Jose2025](https://github.com/Jose2025): reading for most of the game's modes, and the reader in German, French, Italian and Portuguese as well as Spanish ([Tenkaichi3Decomp pull request 302](https://github.com/z3xox/Tenkaichi3Decomp/pull/302)).
- [Prism](https://github.com/ethindp/prism) by ethindp and its contributors: the speech library (MPL-2.0).
- [SDL_GameControllerDB](https://github.com/mdqinc/SDL_GameControllerDB): the community's controller mappings.
- The makers of the Budokai Tenkaichi 4 mod, and Spike and Bandai Namco, who made the original games.
- [glaroc2](https://github.com/glaroc2): the move to BT4, the BT4 and online reading, and testing as a player. The code was written with the help of Claude, an AI by Anthropic.

Dragon Ball Z belongs to its rights holders. This is a fan project with no connection to them.

## License

The same as BT4decomp: [AGPL-3.0](LICENSE), with the [MIT](LICENSE-MIT) parts and third-party notices kept as they were. This fork was changed from the original in December 2026; the commit history shows what changed.
