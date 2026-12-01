# Full Quality Deposits

A TesmioLoader plugin for *Workers & Resources: Soviet Republic*.

When a mine or oil pumpjack is sitting on a deposit, the game normally scales
its output by the richness of that spot ("quality of source"). This plugin
sets that quality to 100% for those buildings, so they produce as if the
deposit were fully rich. A building that is *not* on a deposit is left alone
and still produces nothing.

It works for oil, iron, coal, uranium, gravel and bauxite. You can turn each
of those off in the settings file.

This is unofficial. Test it on a *copy* of a save you care about. Both this
plugin and TesmioLoader are licensed under GNU GPL v3 (see LICENSE).

The hook address shipped in the settings file is the one TesmioLoader
documented for game version **1.2.0.8**. It has **not** been checked against
**1.2.0.9** on this machine. The plugin will try to find the right address
itself. If it cannot, tesmioloader.log will say so, and the steps below show
how to fill it in by hand.

Do not run this together with TesmioLoader's **depletion** plugin. Both hook
the same mine function, and depletion would overwrite quality after this one
had set it.

---

## 1. Install the Visual Studio 2022 Build Tools

You need Microsoft's C++ compiler. The game stays untouched; this only builds
the plugin on your PC.

1. Download **Build Tools for Visual Studio 2022** from Microsoft:
   https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022
   (the "Tools for Visual Studio" section, "Build Tools").
2. Run the installer.
3. Tick **Desktop development with C++**.
4. Click Install and wait until it finishes.

The full Visual Studio 2022 IDE also works, if you already have that with the
C++ workload.

---

## 2. Build the DLL

1. Unzip this folder somewhere easy, for example `C:\full-quality-deposits`.
2. Double-click `build.bat`.
3. A black window should print `[build] done` and the path of
   `full_quality_deposits.dll` in the same folder.

If it says `vcvars64.bat not found`, the C++ tools are not installed. Go back
to step 1.

Advanced option, same result: open an "x64 Native Tools Command Prompt for
VS 2022" in this folder and run:

```
cmake -S . -B cmake-out -G "Visual Studio 17 2022" -A x64
cmake --build cmake-out --config Release
```

---

## 3. Back up your save

Copy the whole save folder (or copy the `.sav` file the game uses) to a safe
place. If something looks wrong, you can put the copy back.

This plugin does not edit the deposit map. It only writes the quality number
on each working mine. That number is stored in the save, so a mine that has
already been "upgraded" may *keep* 100% quality even after you remove the
plugin. The backup is how you undo that.

---

## 4. Install the plugin

1. Find your TesmioLoader folder. It is the folder that contains
   `tesmiolauncher.exe` and a `plugins` subfolder. Typical places:
   - the game folder (where `SOVIET64.exe` is), if you dropped TesmioLoader
     in there
   - a Workshop item folder, if you subscribed to TesmioLoader
2. Copy these two files into that `plugins` folder:
   - `full_quality_deposits.dll`
   - `full_quality_deposits.ini`
3. You can leave the other files (source, LICENSE, this readme) where they
   are. The game does not need them at runtime.

---

## 5. Launch the game the right way

Start the game with **tesmiolauncher.exe**, not with Steam's Play button and
not by double-clicking `SOVIET64.exe`. Plugins only load through the
launcher.

If the launcher has a checkbox list of plugins, make sure
`full_quality_deposits` is ticked.

---

## 6. Check that it loaded

Open `tesmioloader.log` in the TesmioLoader folder (the same folder as
`tesmiolauncher.exe`). After a launch you want a line like:

```
fullqual  hook ok      mine tick at RVA 0x........ - on-deposit type-7 mines will use quality 1.000
```

If you instead see `hook FAILED` or `scan is ambiguous`, the automatic
address search could not pick a unique site for your game build. Follow
section 8, put the address in the ini, and launch again. The plugin will not
patch anything until that line says `hook ok`.

The first time a mine or pumpjack on a deposit is processed, the log also
prints a `first apply` line with the old quality and the new one.

---

## 7. Test in the game

Use a save you have backed up.

1. Find a mine you already built on a weak deposit (quality of source clearly
   below 100%).
2. Unpause for a few seconds, then open that mine's window.
3. "Quality of source" should now read 100% (or whatever you set in the ini),
   and "Current production per workday" should be higher than before, for the
   same workers and power.
4. Do the same with an oil pumpjack that is on an oil field.
5. Optionally place a mine or pumpjack *off* a deposit. It should still show
   no useful quality and should not start producing.

If quality does not change, read tesmioloader.log again. Also make sure you
did not leave the depletion plugin enabled.

---

## 8. If you have to find the address yourself

You only need this if the log said the scan failed or was ambiguous.

The plugin looks for this exact sequence of bytes, which is the start of the
mine-tick function in game version 1.2.0.8:

```
48 8B C4 57 41 56 41 57 48 81 EC 20 01 00 00
```

The number you need is the **RVA**: the offset of that sequence from the
start of `SOVIET64.exe`. In version 1.2.0.8 it was `0x1CC650`. In 1.2.0.9 it
is probably nearby, but that has not been verified here.

### With x64dbg

1. Download x64dbg (the official 64-bit debugger).
2. Work on a *copy* of `SOVIET64.exe`, or attach to the game after it has
   started. Do not write anything back onto the game file.
3. Open `SOVIET64.exe` in x64dbg (File → Open), or start the game and then
   File → Attach and choose `SOVIET64.exe`.
4. Open the Memory Map, find the `SOVIET64.exe` module, and note its
   **base** address (a long hex number).
5. Search for the pattern. In the Command box you can use:

   ```
   findallmem SOVIET64.exe, 48 8B C4 57 41 56 41 57 48 81 EC 20 01 00 00
   ```

   Or: right-click in the CPU window → Search for → Pattern, paste the bytes,
   and search in the `SOVIET64.exe` module only.
6. Each hit is a virtual address. Subtract the module base to get the RVA:

   `RVA = hit address − SOVIET64.exe base`

   Example: if the base is `0x140000000` and a hit is `0x1401CC650`, the RVA
   is `0x1CC650`.
7. If there is only one hit, use that RVA.
8. If there are several, try the one closest to `0x1CC650`. tesmioloader.log
   may already have listed the same candidates.
9. Open `plugins\full_quality_deposits.ini` in Notepad. Set:

   ```
   mine_tick_rva = 0xTHE_NUMBER_YOU_FOUND
   ```

   Keep the `0x` prefix. Save as plain text, not "UTF-8 with BOM".
10. Start the game again with tesmiolauncher.exe and check the log for
    `hook ok`.

### With Ghidra

1. Create a new project and import `SOVIET64.exe`. Let it analyze the file.
2. Search → Memory Search. Choose hex, and paste:

   ```
   48 8B C4 57 41 56 41 57 48 81 EC 20 01 00 00
   ```

3. The image base is often `0x140000000`. RVA = found address minus that
   base (Ghidra also shows an offset / RVA in the result).
4. Put that RVA into `mine_tick_rva` as above.

If the pattern is not found at all, this game build changed the start of
that function, and this version of the plugin cannot hook it safely. Do not
guess an address.

---

## 9. Settings you may want to change

All of these are in `plugins\full_quality_deposits.ini`. After editing, restart
the game with tesmiolauncher.exe.

| Setting | Meaning |
|---|---|
| `enabled` | `1` on, `0` off |
| `quality` | Value written on an on-deposit mine, `1.0` = 100% |
| `oil`, `iron`, `coal`, `uranium`, `gravel`, `bauxite` | `1` to affect that type, `0` to leave it alone |
| `extra_types` | Optional extra type numbers for Deposits Plus custom ores, for example `10,12,13` |
| `scan` | `1` = try to find the address automatically, `0` = only use `mine_tick_rva` |
| `mine_tick_rva` | Manual hook address, used when the scan cannot decide |

---

## 10. Uninstall

1. Close the game.
2. In the TesmioLoader window you can untick `full_quality_deposits`, or
   delete `full_quality_deposits.dll` and `full_quality_deposits.ini` from
   the `plugins` folder.
3. Start the game again with tesmiolauncher.exe.

New mines will go back to the game's normal quality. Mines that already ran
with the plugin may keep 100% quality in that save. To undo that completely,
restore the backup you made in step 3.

---

## Building notes (for reference)

TesmioLoader compiles plugins like this (Visual Studio, 64-bit):

```
cl /O2 /MT /W3 /EHsc /LD /DTSM_RELEASE_VERSION=0.4.6 plugin.cpp /link kernel32.lib
```

`build.bat` in this folder does the same, and adds `/I include` so the
TesmioLoader headers next to the source are found. The plugin targets
TesmioLoader API 4 (loader 0.4.6).
