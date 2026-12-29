# NFSTR Beacon Fix

This small ASI plugin fixes issues with blue and red beacons in certain locations and at specific times of day. For some reason, they were tied to the level lighting, which could end up overriding them. As a result, they become completely white.

## Install

1. Download [NFSTR-Beacon-Fix.zip](https://github.com/battlerudolf/NFSTR-Beacon-Fix/releases/latest/download/NFSTR-Beacon-Fix.zip).
2. Copy `Scripts` into your game folder. Keep `Win32Game.cfg` if prompted.
3. Already have an ASI loader? You're done. Otherwise, put `dinput8.dll` from [Ultimate ASI Loader (Win32)](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/v10.1.4/Ultimate-ASI-Loader.zip) and the included `dinput8.ini` next to the game EXE.

To uninstall, remove `Scripts\NFSTRBeacons.asi`.

Tested on PC 1.1.0.0 (Direct3D 11). If you're updating from an earlier release, replace only `Scripts\NFSTRBeacons.asi` with the game closed.

## What's new in 1.1

The fix now works with additional PC executables that the previous release rejected because their image size differed. It still checks the renderer code and matches the red and blue shaders before replacing them.

## Build

On Windows with Zig 0.13.0:

```powershell
zig cc -target x86-windows-gnu -shared -Os -s -Wall -Wextra -Werror Scripts/beacons.c -lbcrypt -o NFSTRBeacons.dll
Rename-Item NFSTRBeacons.dll NFSTRBeacons.asi
```

`Scripts/flares.h` contains the compiled replacement shaders. If you change `Scripts/flare.hlsl`, run `python Scripts/shaders.py` with Python 3 on Windows before building.

Credits to ThirteenAG for Ultimate ASI Loader. Development and testing assisted by GPT-6.3 Astra. 
