# RE5 Refresh Rate Fix

A small fix for **Resident Evil 5 (Steam, Gold Edition)** crashing on startup on modern PCs.

**Symptom:** you launch the game, a black window appears for a few seconds and then closes. No error appears, or only `res = 1, err = 0x0000007e` from the launcher. Event Viewer shows `re5dx9.exe` crashing with exception `0xc0000005`, usually in `ntdll.dll`.

**Cause:** your display offers **more than 16 different refresh rates**. Modern high-refresh monitors and GPUs often do.

## Install

1. Open your RE5 folder. In Steam: right-click RE5 → Manage → Browse local files. It's usually
   `C:\Program Files (x86)\Steam\steamapps\common\Resident Evil 5`.
2. Copy `dinput8.dll` into that folder, next to `re5dx9.exe`.
3. Launch the game from Steam as normal.

When it's working, a `re5fix.log` file appears in the same folder. It lists the refresh rates your display offers.

**Uninstall:** delete `dinput8.dll` (and `re5fix.log`) from the RE5 folder.

Steam's "Verify integrity of game files" doesn't remove the fix, because it only checks the game's own files.

## What was wrong

At startup the game builds a list of every refresh rate your display supports. It stores the list in a fixed space with room for **16 entries** and never checks that limit. In 2009, no display offered anywhere near 16 rates. A current monitor/GPU combination can offer more. For example:

```
23 24 25 29 30 50 59 60 75 100 104 119 120 144 180 224 240   (17 rates)
```

The 17th entry spills past the end of that space and overwrites part of a return address. The game then jumps into the middle of an unrelated function and crashes a few instructions later. Because of this, the crash looks like an "empty lock" or an `ntdll.dll` fault, and it points away from the real cause.

This explains the folk fixes you'll see on forums: turning off a high-refresh monitor, switching from DisplayPort to HDMI, or using a different monitor. Each of these reduces the number of refresh rates Windows reports.

## What the fix does

`dinput8.dll` loads with the game, as many mods do. It:

1. Passes the game's DirectInput calls straight through to the real Windows `dinput8.dll`, so controls work normally.
2. Waits until Steam has finished unpacking the game.
3. Checks that the game is the expected version, then redirects the refresh-rate function to a replacement that does the same job but **never stores more than 16 rates**. It keeps 60 Hz plus your highest available rates.

The fix contains **no game code** and doesn't modify any game files or the DRM. Everything happens in memory while the game is running. If the game version doesn't match, the fix does nothing and writes `NOT applied` to the log.

## Compatibility

- Tested on: RE5 Gold Edition (Steam), `re5dx9.exe` version 1.0.0.129, Windows 11 (build 26200), AMD Ryzen 7 9800X3D, NVIDIA RTX 4060 Ti, monitor offering 17 refresh rates.
- **DX9 only** (`re5dx9.exe`). The DX10 executable isn't covered.
- Should be harmless on PCs that never crashed, because with 16 or fewer rates it behaves exactly like the original.
- Other mods that also use `dinput8.dll` will conflict. Only one file can have that name.

## Building from source

Source code is in `src/`. It builds with LLVM alone (`clang`, `lld-link`, `llvm-dlltool`); no Windows SDK or Visual Studio is needed:

```
cd src
sh build.sh
```

## Licence

MIT. See `LICENSE`. Resident Evil is a trademark of Capcom. This project is not affiliated with or endorsed by Capcom or Valve.
