# NFSTR Beacon Fix

In some night and dawn races in Need for Speed: The Run, police lights only flash white. This fix brings back the red and blue flashes without changing the white strobes or the light on the road.

## Install

1. Download [NFSTR-Beacon-Fix.zip](https://github.com/kwoja4/NFSTR-Beacon-Fix/releases/latest/download/NFSTR-Beacon-Fix.zip).
2. Copy `Scripts` into your game folder. Keep `Win32Game.cfg` if prompted.
3. Already have an ASI loader? You're done. Otherwise, put `dinput8.dll` from [Ultimate ASI Loader (Win32)](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/v10.1.4/Ultimate-ASI-Loader.zip) and the included `dinput8.ini` next to the game EXE.

To uninstall, remove `Scripts\NFSTRBeacons.asi`.

Tested on PC 1.1.0.0 (Direct3D 11). The EA App executable hasn't been tested. Works without Quick Race.

## Build

On Windows with Zig 0.13.0:

```powershell
zig cc -target x86-windows-gnu -shared -Os -s -Wall -Wextra -Werror beacons.c -lbcrypt -o NFSTRBeacons.dll
Rename-Item NFSTRBeacons.dll NFSTRBeacons.asi
```

`flares.h` contains the compiled replacement shaders. If you change `flare.hlsl`, run `python shaders.py` with Python 3 on Windows before building.

Thanks to ThirteenAG for Ultimate ASI Loader. Development and testing assisted by OpenCode.
