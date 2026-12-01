# Full Quality Deposits

A [TesmioLoader](https://github.com/MaxLegend/TesmioLoader) plugin for *Workers & Resources: Soviet Republic*.

Mines and oil pumpjacks that are already on a deposit produce as if that deposit were 100% rich. Open the building after the game has run for a few seconds: **Quality of source** should read 100%, and **Current production per workday** should be higher for the same workers and power.

A mine or pumpjack placed off a deposit is left alone. It still shows no useful quality and still produces nothing.

Works for oil, iron, coal, uranium, gravel, and bauxite. Each of those can be turned off. Custom deposit types from Deposits Plus can be added in the settings file.

This is an unofficial add-on. It is not affiliated with the game. Use a copy of a save you care about. The plugin and TesmioLoader are both GNU GPL v3 (see [LICENSE](LICENSE)).

Leave TesmioLoader's **depletion** plugin off. Both change the same mine, and depletion will put the richness back after this plugin has raised it.

## Turn it on

You need the game (64-bit) and TesmioLoader 0.4.6.

Back up the save before the first run. The plugin does not paint the deposit map. It changes the quality number stored on each working mine, and that number is saved with the republic. A mine that has already been raised to 100% can stay there after you remove the plugin. The backup is how you put the old quality back.

1. Copy `full_quality_deposits.dll` and `full_quality_deposits.ini` into the TesmioLoader `plugins` folder (the folder next to `tesmiolauncher.exe`).
2. Start the game with **tesmiolauncher.exe**.
3. If the launcher shows a plugin list, tick `full_quality_deposits`.

Steam's Play button and `SOVIET64.exe` do not load plugins.

## In the game

Load the backup copy of your republic and unpause for a few seconds.

1. Open a mine you already built on a weak deposit. Quality of source should be 100% (or whatever you set in the ini), and production per workday should be up.
2. Do the same with an oil pumpjack that is on an oil field.
3. Place a mine or pumpjack off a deposit if you want to check the other case. It should still sit idle.

The first building the plugin updates is also written to `tesmioloader.log`, in the TesmioLoader folder, as a `first apply` line with the old quality and the new one. A healthy startup looks like this:

```
fullqual  hook ok      mine tick at RVA 0x........ - on-deposit type-7 mines will use quality 1.000
```

If that line says `hook FAILED` or `scan is ambiguous`, nothing was changed. The log lists the addresses it found. How to pick one is in [README_STEPS.md](README_STEPS.md).

## Settings

Edit `plugins\full_quality_deposits.ini`, then restart through `tesmiolauncher.exe`. Save the file as plain text. A UTF-8 BOM makes the plugin ignore every setting.

| Setting | What you use it for |
|---|---|
| `enabled` | `1` on, `0` off |
| `quality` | How rich the mine should count as. `1.0` is 100%. Use a number greater than 0 and at most 1 |
| `oil`, `iron`, `coal`, `uranium`, `gravel`, `bauxite` | `1` to include that resource, `0` to leave the game's quality alone |
| `extra_types` | Extra deposit numbers, comma-separated, for Deposits Plus. Copper is often `10`, clay `12`, gas `13` |
| `scan` | Leave this at `1`. It finds the mine function in your game build |
| `mine_tick_rva` | Only fill this in if the log says the automatic search could not choose an address |

## Turn it off

1. Close the game.
2. Untick `full_quality_deposits`, or delete its `.dll` and `.ini` from `plugins`.
3. Start again with `tesmiolauncher.exe`.

New mines use the game's normal quality. Mines that already ran with the plugin may keep 100% in that save. Restore the backup to undo those.

## Building the DLL

`build.bat` compiles `full_quality_deposits.dll`. Compiler setup and the manual address search are in [README_STEPS.md](README_STEPS.md).

## License

Copyright (C) 2026 the authors of this plugin. GNU General Public License v3. See [LICENSE](LICENSE) and [NOTICE.txt](NOTICE.txt).

Derived from TesmioLoader, including its depletion plugin, by [MaxLegend](https://github.com/MaxLegend/TesmioLoader). The files in `include/` come from that project. *Workers & Resources: Soviet Republic* is a trademark of its owners.
