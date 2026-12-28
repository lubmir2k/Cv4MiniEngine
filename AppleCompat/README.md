# Headless engine on Apple Silicon

Builds `Cv4HeadlessMiniEngine` as a native arm64 program with Apple clang. Checked with Xcode 27.3 on
macOS 27.2. The terminal UI (`Cv4MiniEngine`) is not ported; `ENABLE_BUILD_TUI` is off by default here.

```sh
git submodule update --init
AppleCompat/setup-deps.sh          # everything goes into .deps/
.deps/configure.sh build
.deps/venv/bin/ninja -C build
```

Keep `.deps/`, `build/` and any game data out of commits.

## What is in here

- `include/immintrin.h`: SSE to AVX2 through [SIMDe](https://github.com/simd-everywhere/simde), plus BMI2.
  AVX-512 names that SIMDe lacks are declared but never defined, so using one is a link error.
- `include/generator`: `std::generator`, missing from Apple's libc++.
- `include/AppleCompatPrefix.h`: force-included; adds `std::views::enumerate`, also missing.
- `test/CompatTest.cpp`: checks the above.

Both library stand-ins switch themselves off once libc++ provides the feature.

## Matching the Windows build

- `-ffp-contract=off`: clang fuses multiply-add on arm64 by default, which changes float results.
- Python is built with UCS2 strings like the Windows one. String hashes are 64-bit here and 32-bit on
  Windows, so dict and set order can differ in scripts.

## Running

The engine needs `Assets/XML`, `Assets/Python` and `PublicMaps` from a Civilization IV Complete install
(base game, Warlords and Beyond the Sword). Create `~/.config/Beyond the Sword/Cv4MiniEngine.ini`:

```ini
[CV4MINIENGINE]
VanillaCiv4RootDir = /path/to/Civ4
```

```sh
export CV4MINIENGINE_DATADIR="$PWD/Data"
build/Cv4HeadlessMiniEngine [save or scenario] --max-turns 100 --ai-human-seat --end-save
```

Set `XDG_CONFIG_HOME`, `XDG_DATA_HOME` and `XDG_CACHE_HOME` to separate folders to run several games side by side.

## Parity with Windows

Compared with an MSVC x64 build of `local-patches`, using a per-turn dump of both random seeds and all
players, cities, units and map rows. With fixed seeds the dumps are byte-identical in four games:

| start | turns |
|---|---|
| Earth18Civs scenario | 100 |
| new game, Fractal, standard size | 100 |
| two late-game saves made on Windows | 20 each |

End saves are not byte-identical, for two harmless reasons:

- The per-player history maps are `std::unordered_map`s, saved in iteration order, which differs between
  standard libraries. The game reads them by turn number.
- Padding bytes of `OrderData` and `TradeData` are saved uninitialised. They also differ between two runs
  on the same machine.

A later round, with the Windows build of `49e9a9c`, was byte-identical too: a new game played to its end (443
turns, a cultural victory), 100 turns on the Pangaea map, and 20 turns on Windows from a save made on the Mac.
Big_and_Small also matched, but both builds then ignored its overlap option (see `CyEnumBinding.h`), so that
map now comes out differently.

All 34 map scripts of the game play 100 turns on the Mac. Nine of them are byte-identical on Windows with that
fix: Big_and_Small, Great_Plains, Hub, Maze, Medium_and_Small, Ring, Tectonics, Tilted_Axis and Wheel.

Not covered: mods, player bots, and the other map scripts on Windows.
