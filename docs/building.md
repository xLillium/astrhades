# Building Ashen Vow

For a ready-to-play copy, [download the Windows build](https://github.com/xLillium/astrhades/releases/download/v0.1.0/AshenVow-Windows-x64.zip). For a quick change to balance or enemy behavior, [run just the combat tests](../README.md#run-the-combat-tests).

The game uses C++17, MSVC x64, CMake 3.20 or newer, Ninja, a Windows SDK and the static Release build of [Wicked Engine 0.72.157](https://github.com/turanszkij/WickedEngine/tree/42f03d3b89adf2afe6087555b8d96e6399a24dd2). The game repository includes its runtime artwork, textures and sound. You can build and play without Python.

## Use an existing engine build

Open an **x64 Native Tools Command Prompt for Visual Studio** in the game repository. Set `WICKED_HOME` to the **parent** of the Wicked Engine checkout named `source`. The default is `%USERPROFILE%\tools\WickedEngine`.

```bat
set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
.\Build.bat
.\build\CombatTests.exe
.\Play.bat
```

[Build.bat](../Build.bat) uses `%WICKED_HOME%\msvc_env.bat` when present. Otherwise it uses the developer prompt's compiler and tools. These paths are relative to `WICKED_HOME`.

```text
source/
  WickedEngine/
    WickedEngine.h
    shaders/
  build/WickedEngine/
    WickedEngine.lib
    Jolt.lib
    LUA/LUA.lib
    Utility/Utility.lib
    dxcompiler.dll
```

The [CMake project](../CMakeLists.txt) puts the executable in `bin` and copies any shader binaries already present in the engine's Windows template. On a clean build the first launch compiles the missing shaders. Give the loading screen time to finish. Later launches reuse the cache.

## Prepare Wicked Engine once

Skip this section if you already have the layout above. These commands use the same engine revision, compiler settings and Ninja folder layout as the release. Start in the game repository with Git, CMake, Ninja and `cl.exe` on your path. Choose an empty location for the engine checkout.

```bat
set "WICKED_HOME=%USERPROFILE%\tools\WickedEngine"
git clone https://github.com/turanszkij/WickedEngine.git "%WICKED_HOME%\source"
git -C "%WICKED_HOME%\source" checkout --detach 42f03d3b89adf2afe6087555b8d96e6399a24dd2
```

The release machine used MSVC 19.29 and Windows SDK 10.0.19041. With that older SDK, put Microsoft's [d3dcommon.h](https://github.com/microsoft/DirectX-Headers/blob/main/include/directx/d3dcommon.h) in `%WICKED_HOME%\sdk_overlay` so Wicked Engine's DirectX headers see the newer definitions. The next command uses the overlay only if it exists.

```bat
if exist "%WICKED_HOME%\sdk_overlay\d3dcommon.h" set "INCLUDE=%WICKED_HOME%\sdk_overlay;%INCLUDE%"
cmake -S "%WICKED_HOME%\source" -B "%WICKED_HOME%\source\build" -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl -DCMAKE_CXX_COMPILER=cl ^
  -DWICKED_DYNAMIC_LIBRARY=OFF -DWICKED_EMBED_SHADERS=OFF ^
  -DWICKED_EDITOR=OFF -DWICKED_TESTS=OFF -DWICKED_IMGUI_EXAMPLE=OFF ^
  -DWICKED_WINDOWS_TEMPLATE=ON
cmake --build "%WICKED_HOME%\source\build" --target offlineshadercompiler --parallel 6
.\Build.bat
.\Play.bat
```

Building `offlineshadercompiler` pulls in the static engine and copies `dxcompiler.dll` next to it. The game uses a single-configuration Release build. A Visual Studio multi-configuration build places libraries in different directories.

## Package and verify

After building, run the following in PowerShell from the game repository. The first command runs a scripted match to warm the shader cache. Wait for it to finish before packaging.

```powershell
$game = Start-Process .\bin\AshenVow.exe -WindowStyle Hidden -ArgumentList '--qa --tour' -Wait -PassThru
if ($game.ExitCode -ne 0) { throw 'See bin\run.txt' }
.\tools\package.ps1
.\tools\verify.ps1 -Soak
```

[Packaging](../tools/package.ps1) writes `release\AshenVow-Windows-x64.zip` and `release\SHA256SUMS.txt`. It includes precompiled shaders and the engine's notices. It omits preferences, logs, test captures and shader dependency metadata. [Verification](../tools/verify.ps1) extracts the ZIP into a new directory under `build` and uses the GPU to run the game. It requires a working DirectX 12 and audio setup. See the [release measurements](verification.md).

## Optional production tools

| Tool | Purpose | Dependencies |
| --- | --- | --- |
| [forge_surfaces.py](../tools/forge_surfaces.py) | Generate the mosaic, normal maps, stone and lava | Python, NumPy, SciPy, Pillow |
| [engrave.py](../tools/engrave.py) | Generate interface ornaments | Python, NumPy, Pillow |
| [score.py](../tools/score.py) | Synthesize the music, ambience and effects | Python, NumPy, SciPy, FFmpeg |
| [record.py](../tools/record.py) | Capture a complete run and mix the corresponding sound cues | Windows, built game, Python, NumPy, FFmpeg |

The first three scripts overwrite their generated assets. For a new gameplay recording, run `python tools/record.py --width=1920 --height=1080` before packaging so the checksum file includes the new MP4.
