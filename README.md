# MT2 Mixed Brush

Paint many kinds of scenery at once in MMORPG Tycoon 2. Pick several plants, rocks or buildings, and the brush plants one of them at random at every spot.

> 🛟 **Need help or found a bug?** Get support at [support.doodesch.de/mmorpgtycoon2-mixedbrush](https://support.doodesch.de/mmorpgtycoon2-mixedbrush).

![MT2 Mixed Brush - Paint many kinds at once](assets/brand/banner.jpg)

![Six mushrooms selected in the scenery list, and the brush shows a mix of them](assets/pictures/selection.jpg)

[Nexus Mods](https://www.nexusmods.com/mmorpgtycoon2/mods/41) | [GitHub releases](https://github.com/DooDesch-Mods/MMORPGTycoon2-MixedBrush/releases)

## How to use

Open any scenery list and choose the brush as usual.

| Input | Result |
| --- | --- |
| Click on a tile | Selects only this kind, as in the game |
| **Ctrl** + click on a tile | Adds this kind to your selection |
| **Ctrl** + click on a selected tile | Takes it out again |

All selected tiles are highlighted. The preview under the pointer shows the mix, and a click plants exactly what you see. After that the brush rolls a new mix.

| One kind | Mixed |
| --- | --- |
| ![A meadow with one kind of mushroom](assets/pictures/before-one-kind.jpg) | ![The same meadow with six kinds of mushrooms](assets/pictures/after-mixed.jpg) |

## What to expect

- Every selected kind has the same chance.
- Pattern, radius, density, variation, angle, scale and overwrite work as before. The distance between the objects fits the average size of your selection.
- The price is the same as without the mod.
- One undo takes back the whole stroke.
- Without the brush you place one object at a time. With several kinds selected, the next object is a random one of them.
- One kind always stays selected.

## Install

Requires Windows x64, MMORPG Tycoon 2 build 26719430 on Steam and [MT2 Mod Framework](https://www.nexusmods.com/mmorpgtycoon2/mods/25) 0.9.1 or later.

1. Install MT2 Mod Framework.
2. Install the Mixed Brush ZIP with the [Vortex extension](https://www.nexusmods.com/site/mods/2465), or put the folder `doodesch.mixedbrush` into `mods` in your Framework profile.
3. Start the game and load a world.

## Co-op

Mixed Brush works in singleplayer worlds. In a co-op session the mod turns itself off.

## Saves

The brush plants ordinary scenery of the game. Your worlds load without the mod, and everything you painted stays.

## Build

```powershell
cmake -S . -B build -A x64 -DMT2FW_SOURCE=<MT2 Mod Framework source>
cmake --build build --config Release
ctest --test-dir build -C Release
python tools/package_mod.py
```

## License

See [LICENSE.md](LICENSE.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Unofficial mod, not affiliated with VectorStorm.
