# Full Quality Deposits

A [TesmioLoader](https://github.com/MaxLegend/TesmioLoader) plugin for *Workers & Resources: Soviet Republic*.

When a mine or oil pumpjack is sitting on a deposit, the game scales its output by that spot's richness ("quality of source"). This plugin sets that quality to 100% for those buildings, so they produce as if the deposit were fully rich. A building that is not on a deposit is left alone and still produces nothing.

It covers oil, iron, coal, uranium, gravel, and bauxite. Each type can be turned off in the settings file. Extra deposit type numbers, such as ores from Deposits Plus, can be added there too.

This is an unofficial add-on. It is not affiliated with the game. Test it on a copy of a save you care about. The plugin and TesmioLoader are both GNU GPL v3 (see [LICENSE](LICENSE)).

Do not run this together with TesmioLoader's **depletion** plugin. Both hook the same mine function, and depletion would overwrite quality after this one had set it.

## Requirements

- *Workers & Resources: Soviet Republic*, 64-bit. The shipped hook address is the one TesmioLoader documented for game **1.2.0.8**. The plugin scans for the same function prologue and uses a unique match when that address does not fit the installed build.
- TesmioLoader **0.4.6** (plugin API 4).
- To build the DLL yourself: Visual Studio 2022 Build Tools, or the Visual Studio 2022 IDE, with the **Desktop development with C++** workload (MSVC x64 and a Windows SDK).

## Build

1. Install [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022) and select **Desktop development with C++**.
2. Double-click `build.bat`.
3. The window should print `[build] done` and the path of `full_quality_deposits.dll` in this folder.

If it says `vcvars64.bat not found`, the C++ tools are not installed.

The same DLL can be built from an x64 Native Tools Command Prompt for VS 2022:

```
cmake -S . -B cmake-out -G "Visual Studio 17 2022" -A x64
cmake --build cmake-out --config Release
```

`build.bat` uses the same flags TesmioLoader uses for its plugins: `cl /O2 /MT /W3 /EHsc /LD` and `kernel32.lib`.

## Install

Back up the save first. This plugin does not edit the deposit map. It writes the quality number on each working mine, and that number is stored in the save. A mine that has already been raised to 100% can keep that value after you remove the plugin. The backup is how you undo that.

1. Find the TesmioLoader folder that contains `tesmiolauncher.exe` and a `plugins` folder. That is either next to `SOVIET64.exe`, or in the Workshop item folder.
2. Copy these two files into `plugins`:
   - `full_quality_deposits.dll`
   - `full_quality_deposits.ini`
3. Start the game with **tesmiolauncher.exe**. Plugins do not load from Steam's Play button or from `SOVIET64.exe` directly.
4. If the launcher lists plugins, tick `full_quality_deposits`.

## Check the log

Open `tesmioloader.log` in the TesmioLoader folder. A successful load looks like this:

```
fullqual  hook ok      mine tick at RVA 0x........ - on-deposit type-7 mines will use quality 1.000
```

`hook FAILED` or `scan is ambiguous` means the plugin did not patch anything. The log lists the candidate addresses when the scan cannot pick one. Put the right RVA in `mine_tick_rva` and launch again. The steps for finding that address are in [README_STEPS.md](README_STEPS.md). Do not guess an address if the byte pattern is not found.

The first time a mine or pumpjack on a deposit is processed, the log also prints a `first apply` line with the old quality and the new one.

## Settings

All of these are in `full_quality_deposits.ini`. Save it as ANSI or UTF-8 **without** a BOM, then restart through `tesmiolauncher.exe`.

| Setting | Meaning |
|---|---|
| `enabled` | `1` on, `0` off |
| `quality` | Value written on an on-deposit mine. `1.0` is 100%. Must be greater than 0 and at most 1 |
| `oil`, `iron`, `coal`, `uranium`, `gravel`, `bauxite` | `1` to change that type, `0` to leave it alone |
| `extra_types` | Optional extra deposit type numbers, comma-separated, for example `10,12,13` |
| `scan` | `1` searches `SOVIET64.exe` for the mine-tick prologue. `0` uses only `mine_tick_rva` |
| `mine_tick_rva` | Manual hook address. The default `0x1CC650` is from game 1.2.0.8 |

The plugin only writes quality when the current value is greater than 0 and is not NaN, so a building that is not on a deposit is skipped. If the prologue bytes at the chosen address do not match, or the scan finds more than one plausible site, it refuses to hook.

## Uninstall

1. Close the game.
2. Untick `full_quality_deposits` in TesmioLoader, or delete `full_quality_deposits.dll` and `full_quality_deposits.ini` from `plugins`.
3. Start the game again with `tesmiolauncher.exe`.

New mines go back to the game's normal quality. Mines that already ran with the plugin may keep 100% quality in that save. Restore the backup to undo that completely.

## License

Copyright (C) 2026 the authors of this plugin.

GNU General Public License v3. See [LICENSE](LICENSE) and [NOTICE.txt](NOTICE.txt).

This plugin is derived from TesmioLoader, including its depletion plugin, by [MaxLegend](https://github.com/MaxLegend/TesmioLoader). The files in `include/` are copied from that project. *Workers & Resources: Soviet Republic* is a trademark of its owners.
