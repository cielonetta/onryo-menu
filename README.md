# Onryō Menu

A mod menu for **Ghost of Yōtei** (`PPSA26344`, version `02.002.000`) on a jailbroken PS5. It is one ELF payload that waits for
the game, hooks it in memory and opens with a button combination. No game files are changed.

## Showcase

[![Watch the Onryō Menu showcase on YouTube](https://i.ytimg.com/vi/te7QEeXkBiQ/maxresdefault.jpg)](https://youtu.be/te7QEeXkBiQ)

Click the picture to watch the video on YouTube.

![The menu: main page and Play as page](docs/menu.png)

> **Back up your saves first.** Some rows change your save for good: quest steps, skills, upgrades, items and the map.
> The menu asks for a second press on the quest, map, skill and upgrade rows. Crashes are possible.

## Requirements

- A jailbroken PS5 with an ELF loader on port 9021. Tested on firmware 14.42 with nexHEN only.
- Ghost of Yōtei `PPSA26344`, version `02.002.000`. The menu checks the game's code and stops on any other version.

## Use

1. Save your game, then close it fully.
2. Send `Onryo.elf` to port 9021 of the console.
3. Start the game within 10 minutes and load your save.
4. Hold **R3**, then press **D-pad Left**.

D-pad moves and changes values, X selects, O goes back. The game does not see these buttons while the menu is open.
Send the file again each time you start the game. The log is `/data/onryo/onryo.log`.

## Features

- **Player:** god mode, endless spirit, one-hit kills, player size, no clip
- **Play as:** Jin Sakai, Oyuki, Nagato, Jubei and young Atsu, with their own faces. Jin has his four stances: on the weapon wheel,
  katana gives Stone, two katanas Wind, kusarigama Water and odachi Moon
- **Spawn:** enemies, bosses, story characters, Legends monsters and animals
- **Gear:** unlock armor, masks, hats, charms and dyes, sorted by set
- **Perks, skills and items:** single perks, upgrade points, skills, gear upgrades, money, materials, endless ammo
- **Quests:** the game's quests by section, with their state; finish or reset them
- **World:** teleport, time of day, whole map

It works in the story mode only. It does nothing in the online modes, and there are no trophy features.

## Known problems

- **Unlocked armor and dyes do not stay after you restart the game.** You keep a piece for good only when you complete the quest
  that gives it. After a restart, send the menu again and turn the unlocks back on.
- After you switch from Jin back to Atsu, his swords may stay visible until you load a save.
- Atsu's armor does not show on the other characters.
- Oyuki, Nagato and Jubei use Atsu's weapons and moves, as the game itself has it in Most Wanted.

## Build

You need LLVM, Python 3 with Pillow, Windows (the seal uses its Yu Gothic font) and a bash shell, for example Git Bash.

```sh
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
export LLVM=/path/to/llvm/bin
bash menu/build.sh
```

Release v0.50 of the SDK stops at firmware 14.22. For 14.42, build the SDK from commit `ca939c8` and set `PS5_CRT` to the folder with
its `crt1.o`.

`spawn.py`, `sets.py` and the test (`run.sh`, `test_hook.c`) need data read from your own copy of the game. It is not included, and
the build does not need it.

## Credits and license

- [ps5-payload-sdk](https://github.com/ps5-payload-dev/sdk) by John Törnblom and contributors, GPL-3.0
- Menu font: Aileron, CC0, from Pillow
- Written with help from Claude (Anthropic)

GPL-3.0, see `LICENSE`. This is an unofficial fan project for offline use, not connected to Sony Interactive Entertainment or
Sucker Punch Productions. It contains no game files.
